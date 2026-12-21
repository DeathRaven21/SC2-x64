#include "PlatoonUnitAbility.h"
#include "AbilityBlueprint.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishStrategicManager.h"
#include "CAiBrain.h"
#include "CommandControl.h"
#include "GameRules.h"
#include "PlatoonAbility.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <cstring>
#include <stdexcept>

namespace Moho {
PlatoonUseAbilityTask::PlatoonUseAbilityTask(PlatoonTask& parent,Unit& unit,const char* id,
        int radius,unsigned threshold,bool below,const EntityCategory& targets)
    : PlatoonTask(&parent),mUnit(&unit),mAbility(id),mTargets(targets),mRadius(radius),
      mThreshold(threshold),mComparison(below?1:0) {}

int PlatoonUseAbilityTask::Execute() {
    auto* unit=mUnit.Get();
    if (!unit || unit->IsDead()) return kTaskDone;
    if (mPhase==0) {
        auto* base=unit->mSkirmishBase;
        if (!base) return kTaskDone;
        auto* brain=unit->mArmy ? unit->mArmy->GetBrain():nullptr;
        if (!brain || !mSim) throw std::logic_error("missing AI ability owner");
        auto enemies=brain->GetUnitsAroundPoint(mTargets,unit->GetPosition(),float(mRadius),ALLIANCE_Enemy);
        auto count=enemies.mMembers.size();
        if (!((mComparison==0 && count>mThreshold) || (mComparison==1 && count<mThreshold)))
            return kTaskDone;
        auto* ability=FindUnitAbility(*unit,mAbility);
        if (!ability || !ability->mEnabled || !ability->CanActivate(mSim->mTick)) return kTaskDone;
        auto* manager=brain->GetStrategicManager();
        if (!base->mResources || !manager || !ability->mBlueprint)
            throw std::logic_error("missing AI ability budget or blueprint");
        float local=base->mResources->Available(ESKIRMISHRES_All,ECON_ENERGY);
        float energy=manager->mResources->Available(ESKIRMISHRES_All,ECON_ENERGY)+local;
        if (energy>=ability->mBlueprint->mResource.mOnActivate.mSourceAmount) {
            ++mPhase;
            return kTaskAgain;
        }
    } else if (mPhase==1) {
        // No repeat availability or energy test between these two phases.
        IssueUnitAbility(*mSim,*unit,mAbility);
    }
    return kTaskDone;
}

void StartPlatoonAbilities(PlatoonTask& parent,Unit& unit) {
    auto* bp=unit.GetUnitBlueprint();
    if (!bp) return;
    auto category=[&](const char* filter) {
        if (!unit.mSim || !unit.mSim->mRules) throw std::logic_error("missing AI category rules");
        return unit.mSim->mRules->ParseCategory(filter);
    };
    auto start=[&](const char* name,int radius,unsigned threshold,bool below,const EntityCategory& targets) {
        new PlatoonUseAbilityTask(parent,unit,name,radius,threshold,below,targets);
    };
    auto* id=bp->mBlueprintId.c_str();
    if (!std::strcmp(id,"uix0115")) {
        auto* ability=FindUnitAbility(unit,"pullinsmash");
        if (!ability) return;
        bool active=ability->mActivated;
        start("pullinsmash",100,active?1:9,active,category("MOBILE -COMMAND -EXPERIMENTAL"));
    } else if (!std::strcmp(id,"ucx0103")) {
        auto targets=category("MOBILE AIR -EXPERIMENTAL");
        start("bombbouncercharge",25,4,false,targets);
        start("bombbouncermegablast",25,4,false,targets);
    } else if (!std::strcmp(id,"ucx0104d1")) {
        start("stealthfield",45,9,false,category("ALLUNITS -ENGINEER -INSIGNIFICANTUNIT"));
    }
}
} // namespace Moho
