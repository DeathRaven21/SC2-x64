#include "SimSaveDriver.h"
#include "ClientManager.h"
#include "MohoApp.h"
#include "SimChecksum.h"
#include "StatValues.h"
#include "TimeBar.h"

namespace Moho {
namespace {
// The original timer and time bar enclose the unlocked simulation call.
// A stats-tree removal can invalidate the node while that call runs.
class DriverTimer {
    TimeBarScope mScope;
    const char* mName;
    CSimDriver::Clock mClock;
    std::int64_t mStart;
    std::uint64_t mGeneration;
    StatItem* mItem;
    void Lookup(EngineStats& stats) {
        bool created=false;
        mItem=stats.FindUnlocked(mName,true,&created);
        if (created) mItem->SetType(STAT_TYPE_FLOAT);
        SetStatMode(*mItem,STAT_PULSE_TICK);
        mGeneration=stats.mRemovalGeneration;
    }
public:
    DriverTimer(const char* scope,const char* name,CSimDriver::Clock clock)
        : mScope(scope),mName(name),mClock(clock) {
        auto& stats=EngineStats::Get();
        {
            std::lock_guard guard(stats.mMutex);
            Lookup(stats);
        }
        mStart=mClock();
    }
    ~DriverTimer() {
        auto ticks=std::int64_t(std::uint64_t(mClock())-std::uint64_t(mStart));
        auto& stats=EngineStats::Get();
        std::lock_guard guard(stats.mMutex);
        if (mGeneration!=stats.mRemovalGeneration) Lookup(stats);
        AddStatValue(*mItem,float(gpg::time::TicksToMilliseconds(ticks)));
    }
};
} // namespace

IClientManager& CSimDriver::Clients() const {
    return dynamic_cast<CMarshaller&>(mSink).Clients();
}
void CSimDriver::EjectOthers() {
    std::lock_guard guard(mCommandLock);
    Clients().EjectOthers();
    WakePending();
}
void CSimDriver::PollWhileWaiting(MohoAppHost& host) {
    {
        std::lock_guard guard(mCommandLock);
        Clients().Poll();
    }
    bool idle=true;
    for (;;) {
        if (host.Pending()) {
            host.Dispatch();
            idle=true;
        } else if (idle) idle=host.ProcessIdle();
        else break;
    }
    host.SleepAlertable(100);
}

Sim& SimSaveDriver::AcquireSim(MohoAppHost& host) {
    Lock lock(mDriver.mCommandLock);
    ++mAccess;
    mSynchronous=true;
    while (mPhase==Stepping) {
        lock.unlock();
        mDriver.PollWhileWaiting(host);
        lock.lock();
    }
    return mSim;
}

void SimSaveDriver::BindFrameEvent(void* event,FrameEventCallback callback) {
    Lock lock(mDriver.mCommandLock);
    mFrameEvent=event;
    mSetFrameEvent=std::move(callback);
}
void* SimSaveDriver::FrameEvent() const {
    Lock lock(mDriver.mCommandLock);
    return mFrameEvent;
}
unsigned SimSaveDriver::PresentedBeat() const {
    Lock lock(mDriver.mCommandLock);
    return mPresentedBeat;
}

void SimSaveDriver::PublishFrame(SimFramePublisher& publisher) {
    Lock lock(mDriver.mCommandLock);
    PublishFrame(lock,publisher);
}
void SimSaveDriver::PublishFrame(Lock& lock,SimFramePublisher& publisher) {
    mInput.Capture(mDriver);
    lock.unlock();

    SimFrameQueue::Frame frame;
    {
        DriverTimer timer("Sim - Sync","Sim_Sync",mClock);
        frame=std::make_unique<SimFrame>(publisher.Publish(mInput));
    }

    lock.lock();
    SimChecksum sum{};
    if (SIM_ReadChecksum(mSim,frame->mBeat,sum) && sum!=SimChecksum{})
        mDriver.mSink.CheckSync(sum,frame->mBeat);

    const bool paused=frame->mPausedBy!=-1 || frame->mStopped;
    if (paused!=mPaused) {
        mPaused=paused;
        if (!paused) MarkRelease();
        if (mDriver.mSignal) mDriver.mSignal();
    }
    mFrames.Push(std::move(frame));
    if (mSetFrameEvent) mSetFrameEvent(mFrameEvent,true);
}

SimFrameQueue::Frame SimSaveDriver::PopFrame() {
    auto frame=mFrames.Pop();
    mPresentedBeat=frame->mBeat;
    MarkRelease();
    if (mDriver.mSignal) mDriver.mSignal();
    if (mFrames.Empty() && mSetFrameEvent) mSetFrameEvent(mFrameEvent,false);
    return frame;
}
SimFrameQueue::Frame SimSaveDriver::TryTakeFrame() {
    Lock lock(mDriver.mCommandLock);
    if (mFrames.Empty()) return {};
    return PopFrame();
}
SimFrameQueue::Frame SimSaveDriver::TakeFrame(MohoAppHost& host) {
    Lock lock(mDriver.mCommandLock);
    while (mFrames.Empty()) {
        if (mPhase==Stopped) return {};
        lock.unlock();
        mDriver.PollWhileWaiting(host);
        lock.lock();
    }
    return PopFrame();
}
} // namespace Moho
