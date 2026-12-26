#include "SimDriverRuntime.h"
#include "SimPrecision.h"
#include "CommandDecoder.h"
#include "LaunchInfo.h"
#include "SavedGameSimulation.h"
#include "SimBoot.h"
#include "SimDriverConsole.h"
#include "gpg/Log.h"
#include <stdexcept>

namespace Moho {
namespace {
IClientManager& RequireClients(const std::unique_ptr<IClientManager>& clients) {
    if (!clients) throw std::invalid_argument("missing simulation client manager");
    return *clients;
}
} // namespace

std::unique_ptr<SimDriverRuntime> SimDriverRuntime::Create(SimWorkerHost& host,SimDriverStart start,
        RRuleGameRulesImpl& rules,const SimInit& init,const SimSessionOptions& options) {
    return std::make_unique<SimDriverRuntime>(host,std::move(start),
        [&rules,init,options](LaunchInfoBase& launch) -> std::unique_ptr<SimBoot> {
            auto boot=std::make_unique<SimBoot>();
            if (auto* fresh=launch.AsNew()) boot->Launch(*fresh,rules,init,options);
            else if (auto* saved=launch.AsLoad()) LaunchSavedGame(*boot,*saved,rules,init,options);
            else return {};
            return boot;
        });
}

SimDriverRuntime::SimDriverRuntime(SimWorkerHost& host,SimDriverStart start,
                                   Launcher launcher,CSimDriver::Clock clock)
    : mHost(host),mClients(std::move(start.clients)),mReplay(std::move(start.replay)),
      mLaunch(std::move(start.launch)),mLauncher(std::move(launcher)),
      mSend(RequireClients(mClients)),mCommands(mSend,clock),mControl(mCommands,clock) {
    if (!mLaunch || !mLauncher) throw std::invalid_argument("missing simulation launch");
    mCommands.mEpoch=clock();
    static std::once_flag first;
    std::call_once(first,[&] { SimDriverConsole::Interlocked=mHost.Option("/interlocked"); });
    mControl.mSynchronous=SimDriverConsole::Interlocked;
    mCommands.mBeat=1;
    mCommands.mFocusArmy=mLaunch->mUnknown68;
    try {
        Lock lock(mCommands.mCommandLock);
        mWake=mHost.CreateSignal(false);
        mControl.mFrameEvent=mHost.CreateSignal(true);
        mCommands.mSignal=[this] { mHost.SetSignal(mWake,true); };
        mControl.mSetFrameEvent=[this](void* e,bool active) { mHost.SetSignal(e,active); };
        mClients->SetEvent(mWake);
        mSend.SetCommandSource(start.commandSource);
        mWorker=mHost.Launch([this] { RunSimulation(); });
        if (!mWorker) throw std::runtime_error("missing simulation worker");
        if (mControl.mSynchronous) {
            while (mControl.mPhase==SimSaveDriver::Starting) {
                lock.unlock();
                mCommands.PollWhileWaiting(mHost.App());
                lock.lock();
            }
        }
    } catch (...) {
        StopWorkers(false);
        CloseEvents();
        throw;
    }
}
void SimDriverRuntime::SetupWorker(const char* name,int priority) {
    mHost.NameThread(name);
    mHost.SetPriority(priority);
}
void SimDriverRuntime::Wait(unsigned ms) { mHost.WaitSignal(mWake,ms); }

void SimDriverRuntime::RunSimulation() {
    try {
        mHost.ConfigureSimThread();
        SimPrecision precision;
        auto boot=[&] {
            auto launch=std::move(mLaunch);
            auto launcher=std::move(mLauncher);
            return launcher(*launch);
        }();
        if (!boot) {
            mControl.SetPhase(SimSaveDriver::Failed);
            return;
        }
        auto& sim=boot->State();
        mApply=std::make_unique<SimulationCommandSink>(sim);
        mDecoder=std::make_unique<CDecoder>(*mApply,std::move(mReplay),sim.mRules,sim.mLua);
        auto publisher=std::make_unique<SimFramePublisher>(sim);

        Lock lock(mCommands.mCommandLock);
        mClients->Register(0,0x32,*mDecoder);
        mBoot=std::move(boot);
        mControl.mSim=&sim;
        mPublisher=std::move(publisher);
        if (!mStopWorker) {
            mIssue=mHost.Launch([this] { RunIssue(); });
            if (!mIssue) throw std::runtime_error("missing issue worker");
        }
        mControl.PublishFrame(lock,*mPublisher);
        mControl.ChangePhase(SimSaveDriver::Idle);
        while (!mStopWorker) {
            if (!mControl.mSynchronous) {
                if (mControl.ReadyToSave()) {
                    mControl.Write(lock);
                    continue;
                }
                if (mControl.mPhase==SimSaveDriver::Ready) {
                    mControl.ChangePhase(SimSaveDriver::Stepping);
                    mControl.Step(lock,*mPublisher,{});
                    mControl.ChangePhase(SimSaveDriver::Idle);
                    if (!BeatBefore(mClients->AvailableBeat(),mControl.mNextBeat))
                        mControl.ChangePhase(SimSaveDriver::Ready);
                    continue;
                }
            }
            mControl.mChanged.wait(lock);
        }
        mControl.ChangePhase(SimSaveDriver::Stopped);
    } catch (const std::exception& e) {                                        // 0x86c06f
        gpg::LOG_Printf("Sim crashed hard in DoSimBeat(): %s",e.what());
        mControl.SetPhase(SimSaveDriver::Failed);
    }
}

void SimDriverRuntime::RunIssue() {
    try {
        mControl.RunIssue(*this);
    } catch (const std::exception& e) {
        gpg::LOG_Printf("Issue thread failed: %s",e.what());
        Lock lock(mCommands.mCommandLock);
        mStopWorker=true;
        mControl.mChanged.notify_all();
    }
}

void SimDriverRuntime::Poll() {
    auto phase=mControl.State();
    if (phase!=SimSaveDriver::Starting && mPublisher) mControl.Poll(*mPublisher);
}
SimFrameQueue::Frame SimDriverRuntime::TakeFrame() { return mControl.TakeFrame(mHost.App()); }

void SimDriverRuntime::StopWorkers(bool pump) {
    Lock lock(mCommands.mCommandLock);
    if (mIssue) {
        mControl.mStopIssue=true;
        mCommands.mSignal();
        lock.unlock();
        mIssue->Join();
        lock.lock();
        mIssue.reset();
    }
    if (mWorker) {
        mStopWorker=true;
        mControl.mChanged.notify_all();
        while (pump && mControl.mPhase!=SimSaveDriver::Stopped && mControl.mPhase!=SimSaveDriver::Failed) {
            lock.unlock();
            mCommands.PollWhileWaiting(mHost.App());
            lock.lock();
        }
        lock.unlock();
        mWorker->Join();
        lock.lock();
        mWorker.reset();
    }
}
void SimDriverRuntime::Shutdown() {
    StopWorkers(true);
    Lock lock(mCommands.mCommandLock);
    if (!mBoot) return;
    mBoot->DestroySession();
    mControl.PublishFrame(lock,*mPublisher);
    mClients->Unregister(0,0x32,*mDecoder);
    mPublisher.reset();
    mControl.mSim=nullptr;
    mControl.mCollectionState=nullptr;
    mBoot.reset();
}
void SimDriverRuntime::CloseEvents() noexcept {
    if (mWake) {
        mClients->SetEvent(nullptr);
        mHost.CloseSignal(mWake);
        mWake=nullptr;
    }
    if (mControl.mFrameEvent) {
        mHost.CloseSignal(mControl.mFrameEvent);
        mControl.mFrameEvent=nullptr;
    }
}
SimDriverRuntime::~SimDriverRuntime() {
    try {
        Shutdown();
    } catch (const std::exception& e) {
        gpg::LOG_Printf("Simulation shutdown failed: %s",e.what());
        StopWorkers(false);
    }
    CloseEvents();
}
} // namespace Moho
