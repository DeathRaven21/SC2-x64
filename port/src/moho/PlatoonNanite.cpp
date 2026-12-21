#include "PlatoonNanite.h"
#include "AiAttacker.h"
#include "AiMarker.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "BoundsTree.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "PlatoonOrders.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitWeapon.h"

namespace Moho {
// 0x8d62f0. The task uses the current damage of the first weapon.
PlatoonRogueNaniteTask::PlatoonRogueNaniteTask(PlatoonTask& parent) : PlatoonTask(&parent) {
    mPlatoon->mFlag12F=false;
    if (auto* base=mPlatoon->mSkirmishBase; base && mSim->mGraphs) {
        auto goal=mSim->mGraphs->Nearest("RallyPoint",base->mPosition);
        if (draw::CompareVectorBytes(goal,{}))
            MovePlatoon(*mPlatoon,goal,false,false,SQUADCLASS_Attack,true);
    }
    auto units=mPlatoon->Units();
    for (auto* entity:units.mMembers) {
        auto* member=static_cast<Unit*>(entity);
        if (!member || member->IsDead()) continue;
        auto* attacker=member->mAttacker;
        auto* weapon=attacker?attacker->WeaponAt(0):nullptr;
        if (weapon) mThreshold=float(weapon->mAttributes.mDamage*.3);
        break;
    }
}

int PlatoonRogueNaniteTask::Execute() {
    if (auto* target=mTarget.Get(); target && !target->IsDead()) return 50;
    auto* base=mPlatoon->mSkirmishBase;
    if (!base || !base->mState) return kTaskDone;
    auto* brain=mPlatoon->mArmy->GetBrain();
    auto category=mSim->mRules->ParseCategory("COMMAND, STRUCTURE");
    auto units=brain->GetArmyUnitsAroundPoint(category,base->mPosition,base->mState->mRadius,
                                               brain->mArmy->mConstant.mIndex);
    for (auto* entity:units.mMembers) {
        auto* unit=static_cast<Unit*>(entity);
        if (!unit || unit->IsDead() || unit->HasFlag(1) || unit->IsBeingBuilt() || unit->HasState(14))
            continue;
        auto& health=unit->mVariable.mUnknown1C;
        if (health[1]-health[0]>mThreshold) {
            // The original issues an attack against the first damaged ally.
            // It does not assign mTarget here.
            AttackPlatoon(*mPlatoon,*unit,AllAssignedSquads);
            break;
        }
    }
    return 50;
}
} // namespace Moho
