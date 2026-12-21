#include "CommandNavigation.h"
#include "AiAttacker.h"
#include "AiNavigator.h"
#include "CommandQueue.h"
#include "CommandTask.h"
#include "GameRules.h"
#include "HeightMap.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"

namespace Moho {
bool Entity::HasCategory(const std::string& name) const {
    if (!mConstant.mBlueprint || !mSim || !mSim->mRules) return false;
    auto& category=mSim->mRules->LookupCategory(name.c_str());
    return category.mSet.Contains(unsigned(mConstant.mBlueprint->mBlueprintOrdinal));
}

void NotifyCommandIdle(Unit& unit) {
    if (unit.mSkirmishBase) unit.mSkirmishBase->UnitIdle(unit);
}

void UpdateCommandSpeed(Unit& unit) {
    if (unit.IsBeingBuilt() || unit.IsDead() || unit.IsDestroyed()) return;
    auto* queue=unit.mCommandQueue;
    auto* nav=unit.mNavigator;
    if (!queue || !nav) return;
    auto* first=queue->Front();
    auto* second=queue->Second();
    if (unit.HasState(UNITSTATE_Refueling)) return nav->SetSpeedThroughGoal(false);
    if (unit.HasState(UNITSTATE_ForceSpeedThrough) ||
        unit.HasState(UNITSTATE_CannotFindPlaceToLand)) return nav->SetSpeedThroughGoal(true);
    auto* bp=unit.GetUnitBlueprint();
    if (bp && bp->mAir.mCanFly && unit.HasState(UNITSTATE_Guarding) &&
        !unit.HasState(UNITSTATE_Ferrying) && !unit.HasCategory("EXPERIMENTAL"))
        return nav->SetSpeedThroughGoal(true);
    if (first && (unit.HasState(UNITSTATE_AssistMoving) ||
        (IsMovementCommand(first->mVariable.mType) &&
         unit.mUnit890.Get() && unit.mUnit890.Get()!=&unit)))
        return nav->SetSpeedThroughGoal(false);
    nav->SetSpeedThroughGoal(first && second && second->mLinked.empty() &&
                             IsMovementCommand(first->mVariable.mType) &&
                             IsMovementCommand(second->mVariable.mType));
}

bool HasCommandCapability(unsigned caps,EUnitCommandType type) {
    switch (type) {
    case UNITCOMMAND_Stop: return caps&RULEUCC_Stop;
    case UNITCOMMAND_Move:
    case UNITCOMMAND_FormMove:
    case UNITCOMMAND_AggressiveMove:
    case UNITCOMMAND_FormAggressiveMove: return caps&RULEUCC_Move;
    case UNITCOMMAND_Dive: return caps&RULEUCC_Dive;
    case UNITCOMMAND_FormAttack: return caps&(RULEUCC_FormAttack|RULEUCC_Attack);
    case UNITCOMMAND_Attack: return caps&RULEUCC_Attack;
    case UNITCOMMAND_Nuke: return caps&RULEUCC_Nuke;
    case UNITCOMMAND_EMP: return caps&RULEUCC_EMP;
    case UNITCOMMAND_Teleport: return caps&RULEUCC_Teleport;
    case UNITCOMMAND_Guard: return caps&RULEUCC_Guard;
    case UNITCOMMAND_Patrol:
    case UNITCOMMAND_FormPatrol: return caps&RULEUCC_Patrol;
    case UNITCOMMAND_Reclaim: return caps&RULEUCC_Reclaim;
    case UNITCOMMAND_Repair: return caps&RULEUCC_Repair;
    case UNITCOMMAND_Capture: return caps&RULEUCC_Capture;
    case UNITCOMMAND_Sacrifice: return caps&RULEUCC_Sacrifice;
    case UNITCOMMAND_Jump: return caps&RULEUCC_Jump;
    default: return true;
    }
}

bool CanNavigateToCommand(const Unit& unit,const CUnitCommand& command) {
    if (!unit.mNavigator) return false;
    auto movement=unit.mUnitVariable.mMovement;
    if (movement!=RULEUMT_Water && movement!=RULEUMT_SurfacingSub) return true;
    auto* map=unit.mSim ? unit.mSim->mMap : nullptr;
    if (!map) return false;
    float water=map->WaterElevation();
    // The x86 code asks for the target twice. Moving entities supply Z first.
    float z=command.mTarget.Position(false).z;
    float x=command.mTarget.Position(false).x;
    return !(map->Heights().View().Sample(x,z)>water);
}

void IAiAttacker::ClearTarget() {
    SetDesiredTarget(SCommandTarget{});
}

CCommandTask* StopCommand(CCommandTask& task) {
    auto& unit=*task.mUnit;
    if (unit.mAttacker) unit.mAttacker->ClearTarget();
    if (unit.mNavigator) unit.mNavigator->AbortMove(false);
    unit.mVariable.mUnknown116=true;
    task.mResult=AIRESULT_Success;
    return nullptr;
}
} // namespace Moho
