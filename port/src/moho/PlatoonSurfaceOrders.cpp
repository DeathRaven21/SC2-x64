#include "PlatoonSurfaceOrders.h"
#include "AiSkirmishStrategicManager.h"
#include "CAiBrain.h"
#include "EntityDB.h"
#include "GameRules.h"
#include "PlatoonOrders.h"
#include "PlatoonTask.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SkirmishBlueprint.h"
#include "Unit.h"
#include <stdexcept>

namespace Moho {
namespace {
using Action=NeuralSurfaceAction;
using Metric=PlatoonTargetMetric;

NeuralPlatoonOrders::Selection Target(Action action,bool naval,bool probe) {
    switch (action) {
    case Action::LowestHealth: return {Metric::LowestHealth,nullptr};
    case Action::Nearest: return {Metric::Nearest,nullptr};
    case Action::HighestCost:
    case Action::RangedCost: return {Metric::HighestCost,nullptr};
    case Action::Production:
    case Action::RangedProduction: return {Metric::Nearest,"MASSPRODUCTION, ENERGYPRODUCTION"};
    case Action::Shield:
    case Action::RangedShield: return {Metric::Nearest,"SHIELD"};
    case Action::Commander: return {Metric::Nearest,"COMMAND"};
    case Action::Defense:
    case Action::RangedDefense: return {Metric::Nearest,"DEFENSE STRUCTURE"};
    case Action::Mobile: return {Metric::Nearest,naval?"MOBILE LAND, MOBILE NAVAL":"MOBILE LAND"};
    case Action::Engineer: return {Metric::Nearest,"ENGINEER"};
    case Action::AntiSurface:
    case Action::RangedAntiSurface:
        // 0x8f7d00 tests ANTIAIR. Both 0x8f7e00 and 0x8f7f20 then
        // repeat the query with ANTISURFACE before issuing the order.
        return {Metric::Nearest,naval && probe?"DEFENSE STRUCTURE ANTIAIR":"DEFENSE STRUCTURE ANTISURFACE"};
    }
    throw std::out_of_range("invalid neural surface action");
}
} // namespace

NeuralSurfaceOrders::NeuralSurfaceOrders(CPlatoon& platoon,bool naval) : mNaval(naval) {
    auto* squad=platoon.GetSquad(SQUADCLASS_Attack);
    if (!squad || !platoon.mController || !platoon.mSim || !platoon.mSim->mEntities ||
        !platoon.mArmy || !platoon.mArmy->GetBrain() || !platoon.mSim->mRules)
        throw std::logic_error("neural surface attack requires a live attack squad");
    mUnits.Link().MoveToTailOf(&platoon.mSim->mEntities->mEntitySets);
    if (naval) {
        platoon.mFlag12F=true;
    } else {
        auto members=platoon.Units();
        for (auto* member:members.mMembers) {
            auto* unit=static_cast<Unit*>(member);
            if (unit && !unit->IsDead() && unit->HasCategory("ENGINEER")) {
                mHasEngineer=true;
                break;
            }
        }
    }
    auto* rules=platoon.mSim->mRules;
    auto* priorities=naval?"COMMAND, MOBILE ENGINEER, MOBILE -AIR, STRUCTURE":
                           "COMMAND, MOBILE -AIR, STRUCTURE";
    auto first=rules->ParseCategory(priorities);
    mCategory=rules->ParseCategory(priorities);
    mAll=platoon.mArmy->GetSim()->mRules->ParseCategory("ALLUNITS -INSIGNIFICANTUNIT, COMMAND");
    squad->mTargetPriorities={first};
    mRadius=platoon.MaxRange();
    if (!naval && mRadius<75.f) mRadius=75.f;
    mSearchRadius=mRadius*.5f;
    mStrategy=platoon.mArmy->GetBrain()->GetStrategicManager();
    if (mStrategy && mStrategy->mArchetype) {
        for (const auto& plan:mStrategy->mArchetype->mPlatoonPlan)
            if (plan.mPlatoonTaskType==platoon.mController->mType) mAggressiveness=plan.mAggressiveness;
    }
}

bool NeuralSurfaceOrders::Acquire(CPlatoon& platoon,Action action) {
    return NeuralPlatoonOrders::Acquire(platoon,Target(action,mNaval,true));
}

bool NeuralSurfaceOrders::InRange(const CPlatoon& platoon) const {
    return platoon.MaxRange()>=RangeLimit();
}

bool NeuralSurfaceOrders::Ranged(Action action) {
    switch (action) {
    case Action::RangedCost:
    case Action::RangedProduction:
    case Action::RangedShield:
    case Action::RangedDefense:
    case Action::RangedAntiSurface:
        return true;
    default:
        return false;
    }
}

void NeuralSurfaceOrders::Issue(CPlatoon& platoon,Action action) {
    auto select=Target(action,mNaval,false);
    if (Ranged(action)) {
        if (NeuralPlatoonOrders::Acquire(platoon,select))
            AttackPlatoonAtRange(platoon,*mTarget.Get(),RangeLimit());
        return;
    }
    NeuralPlatoonOrders::Issue(platoon,select,mNaval && action!=Action::Engineer);
}
} // namespace Moho
