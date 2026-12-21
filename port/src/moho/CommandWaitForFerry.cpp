#include "CommandWaitForFerry.h"
#include "CommandCallTransport.h"
#include "CommandMove.h"
#include "CommandTaskFactory.h"
#include "Unit.h"

namespace Moho {
namespace {
constexpr auto waiting=1LL<<UNITSTATE_WaitForFerry;
} // namespace

CCommandTask* CommandTaskFactory::WaitForFerry(CCommandTask& parent,
                                              const NavigationGoal& goal,Unit* beacon) {
    return new CUnitWaitForFerryTask(parent,goal,beacon);
}

CUnitWaitForFerryTask::CUnitWaitForFerryTask(CCommandTask& parent,
                                             const NavigationGoal& goal,Unit* beacon)
    : CCommandTask(parent),mParent(&parent),mBeacon(beacon),mGoal(goal) {}

CUnitWaitForFerryTask::~CUnitWaitForFerryTask() {
    if (!mUnit) return;
    mUnit->mUnit784.Set(nullptr);
    mUnit->SetBuildTarget(nullptr);
    mUnit->mUnitVariable.mUnknown20&=~waiting;
}

int CUnitWaitForFerryTask::Execute() {
    auto* beacon=mBeacon.Get();
    if (!beacon || beacon->IsDead()) return kTaskDone;
    switch (mUnknown24) {
    case 0:
        mUnit->mUnitVariable.mUnknown20|=waiting;
        mUnit->SetBuildTarget(beacon);
        // The focus callback can remove the target. Both new tasks report
        // their result to the original dispatcher.
        if (auto* live=mBeacon.Get())
            CreateMoveWithinTask(*mParent,live->GetPosition(),10.f);
        ++mUnknown24;
        return 1;
    case 1:
        mUnknown24=2;
        return 1;
    case 2: {
        if (mUnit->HasState(UNITSTATE_Attached)) break;
        auto* transport=mUnit->mUnit784.Get();
        if (!transport || !transport->HasCategory("TRANSPORTATION")) break;
        CreateCallTransport(*mParent,mUnit->mUnit784.Get());
        ++mUnknown24;
        return 1;
    }
    case 3:
        if (!mUnit->mUnit77C.Get()) return kTaskDone;
        break;
    }
    return 10;
}
} // namespace Moho
