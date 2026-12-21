#include "PlatoonNeuralOrders.h"
#include "AiSkirmishStrategicManager.h"
#include "CAiBrain.h"
#include "EntityDB.h"
#include "GameRules.h"
#include "PlatoonOrders.h"
#include "PlatoonTask.h"
#include "PlatoonTeleport.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SkirmishBlueprint.h"
#include "Unit.h"
#include <stdexcept>

namespace Moho {
namespace {
using Metric=PlatoonTargetMetric;
NeuralPlatoonOrders::Selection AirSelection(NeuralAirAction action) {
    switch (action) {
    case NeuralAirAction::LowestHealth: return {Metric::LowestHealth,nullptr}; // 0x8e5e60
    case NeuralAirAction::Nearest: return {Metric::Nearest,nullptr};           // 0x8e5fa0
    case NeuralAirAction::HighestCost: return {Metric::HighestCost,nullptr};   // 0x8e60e0
    case NeuralAirAction::Production: return {Metric::Nearest,"MASSPRODUCTION, ENERGYPRODUCTION"};
    case NeuralAirAction::Shield: return {Metric::Nearest,"SHIELD"};
    case NeuralAirAction::Commander: return {Metric::Nearest,"COMMAND"};
    case NeuralAirAction::Defense: return {Metric::Nearest,"DEFENSE STRUCTURE"};
    case NeuralAirAction::Structure: return {Metric::Nearest,"STRUCTURE"};
    case NeuralAirAction::MobileAir: return {Metric::Nearest,"MOBILE AIR"};
    case NeuralAirAction::MobileSurface: return {Metric::Nearest,"MOBILE LAND, MOBILE NAVAL"};
    case NeuralAirAction::Engineer: return {Metric::Nearest,"ENGINEER"};
    case NeuralAirAction::AntiAir: return {Metric::Nearest,"DEFENSE STRUCTURE ANTIAIR"};
    }
    throw std::out_of_range("invalid neural air action");
}
} // namespace

bool NeuralPlatoonOrders::Acquire(CPlatoon& platoon,Selection select) {
    EntityCategory parsed;
    if (select.filter) parsed=platoon.mArmy->GetSim()->mRules->ParseCategory(select.filter);
    mTarget.Set(SelectReconTarget(platoon,SQUADCLASS_Attack,select.filter?parsed:mCategory,
                                select.metric,ALLIANCE_Enemy,true,mOrigin,mSearchRadius));
    auto* u=mTarget.Get();
    return u && !u->IsDead();
}

void NeuralPlatoonOrders::Issue(CPlatoon& platoon,Selection select,bool stopFirst) {
    // The order phase repeats the query. A miss still clears every
    // assigned squad in the stop-first variants.
    Acquire(platoon,select);
    if (stopFirst) StopPlatoon(platoon,AllAssignedSquads);
    if (auto* u=mTarget.Get();u && !u->IsDead())
        AttackPlatoon(platoon,*u,!stopFirst,AllAssignedSquads);
}

NeuralAirOrders::NeuralAirOrders(CPlatoon& platoon) {
    auto* attack=platoon.GetSquad(SQUADCLASS_Attack);
    if (!attack || !platoon.mController || !platoon.mSim || !platoon.mSim->mEntities ||
        !platoon.mArmy || !platoon.mArmy->GetBrain() || !platoon.mSim->mRules)
        throw std::logic_error("neural air attack requires a live attack squad");
    mUnits.Link().MoveToTailOf(&platoon.mSim->mEntities->mEntitySets);
    platoon.mFlag12F=true;
    auto type=platoon.mController->mType;
    auto* rules=platoon.mSim->mRules;
    bool air=type==ESKIRMISHPLATOONTASK_NeuralAirAttack;
    const char* priorities=air?"ESCAPEPOD, MOBILE AIR":
        type==ESKIRMISHPLATOONTASK_NeuralBomberAttack?
            "COMMAND, MOBILE ENGINEER, MOBILE -AIR, STRUCTURE":"COMMAND, ALLUNITS";
    auto first=rules->ParseCategory(priorities);
    mCategory=rules->ParseCategory(priorities);
    mName=air?"AirAttack":"BomberAttack";
    mMode=air?16:1;
    mAll=platoon.mArmy->GetSim()->mRules->ParseCategory("ALLUNITS -INSIGNIFICANTUNIT, COMMAND");
    attack->mTargetPriorities={first};
    mSearchRadius=37.5f;
    mStrategy=platoon.mArmy->GetBrain()->GetStrategicManager();
    if (mStrategy && mStrategy->mArchetype) {
        for (auto& plan:mStrategy->mArchetype->mPlatoonPlan)
            if (plan.mPlatoonTaskType==type) mAggressiveness=plan.mAggressiveness;
    }
}

bool NeuralAirOrders::Acquire(CPlatoon& platoon,NeuralAirAction action) {
    return NeuralPlatoonOrders::Acquire(platoon,AirSelection(action));
}

void NeuralAirOrders::Issue(CPlatoon& platoon,NeuralAirAction action) {
    NeuralPlatoonOrders::Issue(platoon,AirSelection(action),action!=NeuralAirAction::Engineer);
}
} // namespace Moho
