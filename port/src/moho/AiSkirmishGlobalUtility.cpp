#include "AiSkirmishGlobalUtility.h"
#include "AiSkirmishBase.h"
#include "Sim.h"
#include "Platoon.h"
#include "Unit.h"

namespace Moho {
bool AiSkirmishGlobalUtility::Schedule(Unit& unit) {
    if (mPending.empty() && mLastTick!=mSim->mTick) {
        mLastTick=mSim->mTick;
        return true;
    }
    for (auto& entry:mPending)
        if (entry.Get()==&unit) return false;
    InsertWeak(mPending,mPending.size(),1,ScopedWeakPtr<Unit>(&unit));
    return false;
}

void AiSkirmishGlobalUtility::ProcessIdleUnit() {
    if (!mActive || mPending.empty() || mLastTick==mSim->mTick) return;
    auto* unit=mPending.front().Get();
    // Stale entries consume the queue entry but leave this tick available.
    if (unit && !unit->IsDead() && unit->mSkirmishBase) {
        mLastTick=mSim->mTick;
        unit->mSkirmishBase->Assign(*unit);
    }
    mPending.erase(mPending.begin());
}
bool AiSkirmishGlobalUtility::TrySchedulePlatoon(CPlatoon& platoon) {
    const auto tick=unsigned(mSim->mTick);
    if (tick>mLastPlatoonTick+3u) {
        while (!mPlatoonQueue.empty() && !mPlatoonQueue.front().Get())
            mPlatoonQueue.erase(mPlatoonQueue.begin());
        if (mPlatoonQueue.empty()) {
            mLastPlatoonTick=tick;
            mCurrentPlatoon.Set(nullptr);
            return true;
        }
        if (mPlatoonQueue.front().Get()==&platoon) {
            mPlatoonQueue.erase(mPlatoonQueue.begin());
            mLastPlatoonTick=tick;
            mPlatoonWait=0;
            mCurrentPlatoon.Set(mPlatoonQueue.empty() ? nullptr:mPlatoonQueue.front().Get());
            return true;
        }
    }
    for (const auto& entry:mPlatoonQueue)
        if (entry.Get()==&platoon) return false;
    InsertWeak(mPlatoonQueue,mPlatoonQueue.size(),1,ScopedWeakPtr<CPlatoon>(&platoon));
    return false;
}

void AiSkirmishGlobalUtility::ProcessPlatoon() {
    // This queue advances even when the other three updates are inactive.
    if (!mCurrentPlatoon.Get() || mPlatoonQueue.empty()) {
        mPlatoonWait=0;
        return;
    }
    if (++mPlatoonWait<=6) return;
    mPlatoonQueue.erase(mPlatoonQueue.begin());
    mPlatoonWait=0;
    // The original leaves the watched pointer intact after timing out
    // the last queued platoon. A successful new request clears it.
    if (!mPlatoonQueue.empty()) mCurrentPlatoon=mPlatoonQueue.front();
}

void AiSkirmishGlobalUtility::Update() {
    UpdateArmies();
    ProcessIdleUnit();
    ProcessExpansion();
    ProcessPlatoon();
}
} // namespace Moho
