#include "PlatoonCapture.h"
#include "IssueCommand.h"
#include "Platoon.h"
#include "Unit.h"

namespace Moho {
Unit* FirstLiveMember(const CPlatoon& platoon) {
    auto selection=platoon.Units();
    for (auto* entity:selection.mMembers) {
        auto* unit=static_cast<Unit*>(entity);
        if (unit && !unit->IsDead()) return unit;
    }
    return nullptr;
}

PlatoonEngineerCaptureTask::PlatoonEngineerCaptureTask(PlatoonTask& parent,Unit* target)
    : PlatoonTask(&parent),mTarget(target) {
    mBuilder.Set(FirstLiveMember(*mPlatoon));
}

int PlatoonEngineerCaptureTask::Execute() {
    auto* builder=mBuilder.Get();
    auto* target=mTarget.Get();
    if (!builder || builder->IsDead() || !target || target->IsDead()) return kTaskDone;
    if (mPhase==0) {
        UnitSet units;
        units.Insert(builder);
        SCommandTarget destination(target);
        SUnitCommand order(UNITCOMMAND_Capture);
        order.mTarget=destination.Snapshot();
        UNIT_IssueCommand(*mSim,order,units,false,UNIT_CanIssueCommand);
        ++mPhase;
    }
    return mPhase==1?10:1;
}
} // namespace Moho
