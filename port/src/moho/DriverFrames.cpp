#include "SimSaveDriver.h"
#include "ClientManager.h"
#include "MohoApp.h"
#include "SimChecksum.h"
#include "SimDriverConsole.h"
#include "SimulationTime.h"
#include "StatValues.h"
#include "TimeBar.h"
#include <chrono>
#include <thread>
#include <stdexcept>
extern "C" {
#include <lua.h>
#include <lstate.h>
#include <lgc.h>
}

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
    if (!mSim) throw std::logic_error("simulation unavailable");
    ++mAccess;
    mSynchronous=true;
    while (mPhase==Stepping) {
        lock.unlock();
        mDriver.PollWhileWaiting(host);
        lock.lock();
    }
    return *mSim;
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

bool LuaCollectionLimit(unsigned current,unsigned baseline,float multiplier) {
    // FISTP truncates to a signed qword. The comparison uses only its low
    // dword, even when the product crosses the 32-bit allocation boundary.
    const double bytes=double(baseline)*multiplier;
    const auto threshold=bytes>=-0x1p63 && bytes<0x1p63 ? unsigned(std::int64_t(bytes)):0u;
    return current>=threshold;
}
unsigned LuaAllocatedBytes(lua_State* state) {
    const auto kib=unsigned(lua_gc(state,LUA_GCCOUNT,0));
    return (kib<<10)+unsigned(lua_gc(state,LUA_GCCOUNTB,0));
}
void SimSaveDriver::CheckCollection(Lock& lock) {
    TimeBarScope scope("Sim - STW GC");
    auto* L=mSim->mLua;
    if (!L) return;
    const auto bytes=LuaAllocatedBytes(L);
    if (L!=mCollectionState) {
        mCollectionState=L;
        mCollectionBase=bytes;
    }
    // LuaPlus lowers its recorded minimum on completion of an automatic
    // cycle. The native host observes a completed collector between beats.
    if (G(L)->gcstate==GCSpause && bytes<mCollectionBase) mCollectionBase=bytes;
    if (!LuaCollectionLimit(bytes,mCollectionBase,3.f)) return;
    lock.unlock();
    // LuaPlus option 11 completes an in-progress cycle. Option 2 starts
    // one full collection even if the collector was already idle.
    if (G(L)->gcstate!=GCSpause) {
        while (!lua_gc(L,LUA_GCSTEP,0)) {}
    }
    lua_gc(L,LUA_GCCOLLECT,1);
    mCollectionBase=LuaAllocatedBytes(L);
    lock.lock();
}

SimStepTiming SimSaveDriver::Timing() const {
    Lock lock(mDriver.mCommandLock);
    return mTiming;
}
unsigned SimSaveDriver::NextBeat() const {
    Lock lock(mDriver.mCommandLock);
    return mNextBeat;
}
void SimSaveDriver::Poll(SimFramePublisher& publisher,const Delay& delay) {
    PollLocked(SimDriverConsole::Interlocked,[&](Lock& lock) { Step(lock,publisher,delay); });
}
void SimSaveDriver::Step(SimFramePublisher& publisher,const Delay& delay) {
    Lock lock(mDriver.mCommandLock);
    Step(lock,publisher,delay);
}
void SimSaveDriver::Step(Lock& lock,SimFramePublisher& publisher,const Delay& delay) {
    if (!mSim) throw std::logic_error("simulation unavailable");
    if (mSim->mLua!=mCollectionState) {
        mCollectionState=mSim->mLua;
        mCollectionBase=mCollectionState ? LuaAllocatedBytes(mCollectionState):0;
    }
    const auto start=mClock();
    const auto beat=mNextBeat++;
    lock.unlock();
    {
        DriverTimer timer("Sim - Dispatch","Sim_Dispatch",mClock);
        mDriver.Clients().DispatchBeat(beat);
        if (unsigned ms=unsigned(SimDriverConsole::DebugDelay)) {
            if (delay) delay(ms);
            else std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        }
    }
    lock.lock();
    PublishFrame(lock,publisher);
    if (!mPaused) {
        auto ticks=std::int64_t(std::uint64_t(mClock())-std::uint64_t(start));
        auto duration=gpg::time::TicksToMilliseconds(ticks);
        float sample=float(duration);
        // Only the first comparison sees the unrounded x87 result.
        if (duration>100.) ++mTiming.over100;
        if (sample>500.f) ++mTiming.over500;
        if (sample>1000.f) ++mTiming.over1000;
        mTiming.samples.Push(sample);
        int limit=GameSpeedFromMultiplier(1000.f/mTiming.samples.Median()*SecondsPerTick);
        if (limit!=mTiming.speedLimit) {
            mTiming.speedLimit=limit;
            mDriver.Clients().SetSpeedLimit(limit);
        }
    }
    CheckCollection(lock);
}

void SimSaveDriver::PublishFrame(SimFramePublisher& publisher) {
    Lock lock(mDriver.mCommandLock);
    PublishFrame(lock,publisher);
}
void SimSaveDriver::PublishFrame(Lock& lock,SimFramePublisher& publisher) {
    if (!mSim) throw std::logic_error("simulation unavailable");
    mInput.Capture(mDriver);
    lock.unlock();

    SimFrameQueue::Frame frame;
    {
        DriverTimer timer("Sim - Sync","Sim_Sync",mClock);
        frame=std::make_unique<SimFrame>(publisher.Publish(mInput));
    }

    lock.lock();
    SimChecksum sum{};
    if (SIM_ReadChecksum(*mSim,frame->mBeat,sum) && sum!=SimChecksum{})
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
        if (mPhase==Stopped || mPhase==Failed) return {};
        lock.unlock();
        mDriver.PollWhileWaiting(host);
        lock.lock();
    }
    return PopFrame();
}
} // namespace Moho
