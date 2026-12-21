#include "CommandTaskActions.h"
#include "AiAttacker.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishStrategicManager.h"
#include "AiTransport.h"
#include "ArmyStats.h"
#include "CAiBrain.h"
#include "CommandList.h"
#include "CommandQueue.h"
#include "EntityScript.h"
#include "InfluenceMap.h"
#include "IssueCommand.h"
#include "SimArmy.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitAnimationMap.h"
#include "UnitBlueprint.h"
#include "EntityKill.h"

namespace Moho {
namespace {
bool OutsidePlayableArea(const Unit& unit) {
    if (!unit.mSim || !unit.mSim->mMap) return false;
    const auto& bounds=unit.mSim->mMap->PlayableArea();
    const auto& p=unit.GetPosition();
    return p.x<float(bounds.x0) || p.z<float(bounds.y0) ||
           p.x>float(bounds.x1) || p.z>float(bounds.y1);
}

void RecordLoss(Unit& unit,Entity* instigator) {
    auto* army=unit.mArmy;
    if (!army) return;
    if (auto* brain=army->GetBrain()) {
        if (brain->GetStrategicManager()) army->GetBrain()->GetStrategicManager()->UnitDestroyed(unit);
    }
    if (auto* base=unit.mSkirmishBase) base->UnitDestroyed(unit);
    auto* bp=unit.GetUnitBlueprint();
    float mass=bp->mEconomy.mMassValue,energy=bp->mEconomy.mEnergyValue;
    if (unit.IsBeingBuilt()) {
        mass*=unit.mVariable.mUnknown64;
        energy*=unit.mVariable.mUnknown64;
    }
    if (auto* stats=army->GetStats()) {
        stats->AddBlueprintStat("Units_Killed",bp,1);
        army->GetStats()->Add("Units_Killed",1);
        army->GetStats()->Add("Units_MassValue_Lost",mass);
        army->GetStats()->Add("Units_EnergyValue_Lost",energy);
    }
    if (unit.mPlatoon) {
        auto& count=unit.mPlatoon->mValue108;
        count=int(unsigned(count)+1);
    }
    army->RemoveFromPlatoon(unit);
    if (auto* map=army->GetInfluenceMap()) map->Remove(unit.GetId());
    if (!instigator || !army->IsEnemy(instigator->ArmyIndex())) return;
    auto* enemy=instigator->mArmy;
    auto* stats=enemy->GetStats();
    if (!stats) return;
    stats->Add("Enemies_Killed",1);
    enemy->GetStats()->AddBlueprintStat("Enemies_Killed",bp,1);
    enemy->GetStats()->Add("Enemies_MassValue_Destroyed",mass);
    enemy->GetStats()->Add("Enemies_EnergyValue_Destroyed",energy);
    if (unit.HasCategory("COMMAND"))
        enemy->GetStats()->Add("Enemies_Commanders_Destroyed",1);
    else if (unit.HasCategory("EXPERIMENTAL"))
        enemy->GetStats()->Add("Enemies_Experimentals_Destroyed",1);
}
} // namespace

void CommandTaskActions::Kill(Unit& unit,Entity* instigator,const char* reason,float overkill) {
    if (unit.IsDead()) return;
    ScopedWeakPtr<Unit> alive(&unit);
    ScopedWeakPtr<Entity> killer(instigator);
    bool allowed=CheckCanBeKilled(unit);
    if (!alive.Get()) return;
    if (!allowed && !(unit.HasCategory("COMMAND") && OutsidePlayableArea(unit))) return;

    unit.mUnitVariable.mUnknown20|=1ll<<UNITSTATE_NoCost;
    if (auto* carrier=unit.mUnit77C.Get()) {
        if (carrier->mTransport && unit.mParent.Get()) carrier->mTransport->Detach(&unit);
        if (!alive.Get()) return;
        unit.mUnit77C.Set(nullptr);
        overkill=10;
    }
    if (unit.IsBeingBuilt() && unit.mVariable.mUnknown64<.5f) overkill=10;
    if (unit.mAttacker) unit.mAttacker->OnHaltFire();
    if (!alive.Get()) return;
    CallEntityMethod(unit,"SetDead");
    if (!alive.Get()) return;

    if (!MarkKilled(unit)) return;
    unit.mUnknown9B1=true;
    if (unit.mTransport) unit.mTransport->DetachAll(true);
    if (!alive.Get()) return;
    if (unit.mCommandQueue) unit.mCommandQueue->Clear();
    if (!alive.Get()) return;
    if (unit.mAlternateQueue) unit.mAlternateQueue->Clear();
    if (!alive.Get()) return;
    if (unit.mCommandIL) unit.mCommandIL->mCommands.clear();
    unit.DistributeExperience(killer.Get());
    if (!alive.Get()) return;

    std::optional<std::string> animation;
    if (unit.mAnimationMap) {
        animation=EntityKillMethod(unit,"GetDeathAnimOverride",killer.Get(),reason,nullptr);
        if (!alive.Get()) return;
        if (animation && unit.mAnimationMap && unit.mSim && unit.mSim->mRules)
            unit.mAnimationMap->Bind("death_normal",*animation,1,*unit.mSim->mRules);
    }
    if (auto* state=unit.mUnitAnimation) CostumeAnimation(*state,"Killed",-1,reason,-1);
    if (!alive.Get()) return;
    if (animation && unit.mAnimationMap) unit.mAnimationMap->Clear("death_normal",1);
    EntityKillMethod(unit,"OnKilled",killer.Get(),reason,&overkill);
    if (alive.Get()) RecordLoss(unit,killer.Get());
}
} // namespace Moho
