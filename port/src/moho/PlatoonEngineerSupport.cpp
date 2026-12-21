#include "PlatoonEngineerSupport.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishItem.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "IssueCommand.h"
#include "Platoon.h"
#include "PlatoonCapture.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SkirmishBlueprint.h"
#include "Unit.h"

namespace Moho {
namespace {
void IdleMembers(const CPlatoon& platoon) {
    auto members=platoon.Units();
    for (auto* entity:members.mMembers) {
        auto& unit=*static_cast<Unit*>(entity);
        if (auto* base=unit.mSkirmishBase) base->UnitIdle(unit);
    }
}

const RAiSkirmishEngineerBlueprint* Engineer(const CPlatoon& platoon) {
    auto* item=platoon.mItem;
    return item?dynamic_cast<const RAiSkirmishEngineerBlueprint*>(item->mBlueprint):nullptr;
}

bool Available(const Unit& unit,const Unit& builder) {
    auto guards=unit.mGuards;
    int count=0;
    for (auto* guard:guards.mMembers)
        if (guard && guard!=&builder && guard->HasCategory("ENGINEER")) ++count;
    return count<3;
}

void Send(Sim& sim,EUnitCommandType type,UnitSet& selection,Unit& target) {
    SCommandTarget destination(&target);
    SUnitCommand order(type);
    order.mTarget=destination.Snapshot();
    UNIT_IssueCommand(sim,order,selection,false,UNIT_CanIssueCommand);
}
} // namespace

PlatoonEngineerAssistTask::PlatoonEngineerAssistTask(PlatoonTask& parent)
    : PlatoonTask(&parent),mBuilder(FirstLiveMember(*mPlatoon)) {}             // 0x8cae90

int PlatoonEngineerAssistTask::Execute() {
    auto* builder=mBuilder.Get();
    if (!builder || builder->IsDead()) return kTaskDone;
    if (mPhase==1) {
        IdleMembers(*mPlatoon);
        return kTaskDone;
    }
    if (mPhase) return 1;
    UnitSet selection;
    selection.Insert(builder);
    auto* base=builder->mSkirmishBase;
    if (!base) return kTaskDone;
    auto* brain=builder->mArmy->GetBrain();
    auto* bp=Engineer(*mPlatoon);
    if (!bp) return kTaskDone;
    auto candidates=brain->GetArmyUnitsAroundPoint(
        mSim->mRules->ParseCategory(bp->mCategoryCheck.c_str()),base->mPosition,
        base->mState->mRadius,brain->mArmy->mConstant.mIndex);
    ++mPhase;
    for (auto* entity:candidates.mMembers) {
        auto* unit=static_cast<Unit*>(entity);
        if (unit && !unit->IsDead() && Available(*unit,*builder)) {
            Send(*mSim,UNITCOMMAND_Guard,selection,*unit);
            return 75;
        }
    }
    return 10;
}

PlatoonEngineerRepairUnfinishedTask::PlatoonEngineerRepairUnfinishedTask(PlatoonTask& parent)
    : PlatoonTask(&parent),mBuilder(FirstLiveMember(*mPlatoon)) {}             // 0x8d2a50

int PlatoonEngineerRepairUnfinishedTask::Execute() {
    auto* builder=mBuilder.Get();
    if (!builder || builder->IsDead() || mPhase==1) return kTaskDone;
    if (mPhase==2) {
        IdleMembers(*mPlatoon);
        return kTaskDone;
    }
    if (mPhase) return 1;
    UnitSet selection;
    selection.Insert(builder);
    auto* base=builder->mSkirmishBase;
    if (!base) return kTaskDone;
    auto* brain=builder->mArmy->GetBrain();
    auto* bp=Engineer(*mPlatoon);
    if (!bp) return kTaskDone;
    auto candidates=brain->GetArmyUnitsAroundPoint(
        builder->mSim->mRules->ParseCategory(bp->mCategoryCheck.c_str()),builder->GetPosition(),
        base->mState->mRadius,brain->mArmy->mConstant.mIndex);
    for (auto* entity:candidates.mMembers) {
        auto* unit=static_cast<Unit*>(entity);
        if (unit && !unit->IsDead() && unit->IsBeingBuilt() && !unit->HasState(54)) {
            ++mPhase;
            Send(*mSim,UNITCOMMAND_Repair,selection,*unit);
            return 75;
        }
    }
    mPhase=2;
    return 10;
}
} // namespace Moho
