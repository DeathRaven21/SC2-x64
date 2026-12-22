#include "SimSaveDriver.h"
#include "ClientManager.h"
#include "SimDriverConsole.h"
#include "SimulationTime.h"
#include "TimeBar.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Moho {
namespace {
using Ticks=std::int64_t;
Ticks Subtract(Ticks a,Ticks b) { return Ticks(std::uint64_t(a)-std::uint64_t(b)); }
Ticks Add(Ticks a,Ticks b) { return Ticks(std::uint64_t(a)+std::uint64_t(b)); }
int ToInt(float value) {
    return value>=-0x1p31f && value<0x1p31f ? int(value):INT32_MIN;
}
} // namespace

SimSaveDriver::Phase SimSaveDriver::State() const {
    Lock lock(mDriver.mCommandLock);
    return mPhase;
}
void SimSaveDriver::StopIssue() {
    Lock lock(mDriver.mCommandLock);
    mStopIssue=true;
    if (mDriver.mSignal) mDriver.mSignal();
}

// Called after polling clients, with the command lock held. A zero wait
// keeps the lock for the next pass. Advance carries the inclusive count.
unsigned SimSaveDriver::Issue(Ticks now) {
    unsigned wait=10;
    auto& clients=mDriver.Clients();
    if (mLastRelease && !mHolds && mFrames.Size()<10) {
        const unsigned beat=mDriver.mBeat;
        unsigned target=beat-1;
        if (mPaused) {
            const unsigned limit=mPresentedBeat+98;
            const unsigned partial=clients.PartiallyQueuedBeat();
            if (!BeatBefore(partial,beat)) {
                target=BeatAfter(partial,limit) ? limit:partial;
            } else if (mDriver.mPendingSince && !BeatAfter(beat,limit)) {
                const auto due=Add(mDriver.mPendingSince,gpg::time::MillisecondsToTicks(250.f));
                if (due<now) target=beat;
                else wait=unsigned(std::min(10.,gpg::time::TicksToMilliseconds(Subtract(due,now))));
            }
        } else {
            const float speed=GameSpeedMultiplier(clients.EffectiveGameSpeed());
            const float interval=SecondsPerTick/speed*1000.f;
            const float dueMs=float(int(beat-mPresentedBeat))*interval-SimDriverConsole::Lag;
            const auto due=Add(mLastRelease,gpg::time::MillisecondsToTicks(dueMs));
            if (due<now) {
                const float late=float(gpg::time::TicksToMilliseconds(Subtract(now,due)));
                const float rate=1.f/interval;
                target=beat+unsigned(ToInt(std::floor(rate*late)));
                const unsigned limit=mPresentedBeat+unsigned(std::min(99,ToInt(rate*2000.f)));
                if (BeatAfter(target,limit)) target=limit;
                else wait=0;
            } else {
                const float remaining=float(gpg::time::TicksToMilliseconds(Subtract(due,now)));
                wait=unsigned(std::min(10,ToInt(std::ceil(remaining))));
            }
        }
        if (!BeatBefore(target,beat)) {
            mDriver.mSink.Advance(target-beat+1);
            mDriver.mBeat=target+1;
            mDriver.mPendingSince=0;
        }
    }
    if (mPhase==Idle && !BeatBefore(clients.AvailableBeat(),mNextBeat)) {
        mPhase=Ready;
        mChanged.notify_all();
    }
    return wait;
}

void SimSaveDriver::RunIssue(SimIssueHost& host) {
    host.SetupWorker("Issue",2);
    TimeBar::SetThreadColor(0xff00ff00);
    TimeBarScope running("IssueThread -- running");
    Lock lock(mDriver.mCommandLock);
    while (!mStopIssue) {
        mDriver.Clients().Poll();
        const auto now=Subtract(mClock(),mDriver.mEpoch);
        const unsigned delay=Issue(now);
        if (!delay) continue;
        lock.unlock();
        {
            TimeBarScope waiting("IssueThread -- waiting");
            host.Wait(delay);
        }
        if (SimDriverConsole::IssueThreadDebugLevel>=2) {
            const auto elapsed=Subtract(Subtract(mClock(),mDriver.mEpoch),now);
            (void)gpg::time::TicksToMicroseconds(elapsed);
        }
        lock.lock();
    }
}
} // namespace Moho
