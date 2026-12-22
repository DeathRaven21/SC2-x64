#include "PlatoonMoveNear.h"
#include "IssueCommand.h"
#include "PlatoonTransportTask.h"
#include "Unit.h"

namespace Moho {
PlatoonMoveNearTask::PlatoonMoveNearTask(PlatoonTask& parent,gpg::Vector3 goal,
                                         ESquadClass squad,float radius)
    : PlatoonTask(&parent),mGoal(goal),mRadius(radius),mSquad(squad) {}

int PlatoonMoveNearTask::Execute() {
    // Both phases use the scout squad regardless of the saved squad value.
    if (mPhase==0) {
        auto scouts=PlatoonScoutUnits(*mPlatoon);
        SUnitCommand order(UNITCOMMAND_Move);
        order.mTarget={STITARGET_Position,{0xf0000000u},mGoal};
        if (auto* c=UNIT_IssueCommand(*mPlatoon->mSim,order,scouts,false,UNIT_CanIssueCommand))
            mCommands.emplace_back(c);
        return 50;
    }
    if (mPhase!=1) return 1;
    PruneCommands();
    if (!mCommands.empty()) {
        auto scouts=PlatoonScoutUnits(*mPlatoon);
        for (auto* member:scouts.mMembers) {
            const auto& position=static_cast<Unit*>(member)->GetPosition();
            float x=position.x-mGoal.x,z=position.z-mGoal.z;
            if (z*z+x*x>mRadius*mRadius) return 30;
        }
    }
    return kTaskDone;
}
} // namespace Moho
