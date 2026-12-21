#include "UnitCreated.h"
#include "AiAttacker.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishStrategicManager.h"
#include "ArmyStats.h"
#include "CAiBrain.h"
#include "EntityScript.h"
#include "SimArmy.h"
#include "SimSpawn.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitConstruction.h"

namespace Moho {
namespace {
bool CountsAsActive(Unit& unit) {
    return unit.GetUnitBlueprint()->mGeneral.mCapCost>0 || unit.HasCategory("COMMAND");
}
} // namespace

void NotifyUnitCreated(Unit& unit,const SUnitCreationData& data) {
    ScopedWeakPtr<Unit> alive(&unit);
    ScopedWeakPtr<Unit> requestedBuilder(data.mBuilder);
    CallEntityMethod(unit,"OnCreate",data.mData);
    if (!alive.Get()) return;
    if (!data.mFlag30) {
        unit.mUnitVariable.mUnknown20|=1ll<<UNITSTATE_BeingBuilt;
        unit.mVariable.mUnknown114=true;
        unit.mArmy->GetStats()->AddBlueprintStat("Units_BeingBuilt",unit.GetUnitBlueprint(),1);
        NotifyBuildUnit(unit,"OnStartBeingBuilt",requestedBuilder.Get(),LayerName(unit.mVariable.mLayer));
        if (alive.Get() && unit.mAttacker) unit.mAttacker->SetAttackEnabled(false);
        return;
    }

    NotifyBuildUnit(unit,"OnStopBeingBuilt",unit.mRelatedUnit.Get(),LayerName(unit.mVariable.mLayer));
    if (!alive.Get()) return;
    if (auto* brain=unit.mArmy->GetBrain();brain && brain->mCommandSpending) {
        auto* manager=unit.mArmy->GetBrain()->GetStrategicManager();
        if (manager) {
            manager->UnitCompleted(unit);
            if (!alive.Get()) return;
            auto* builder=unit.mRelatedUnit.Get();
            if (builder && builder->mSkirmishBase) builder->mSkirmishBase->UnitCompleted(unit);
            else if (CountsAsActive(unit) || unit.HasCategory("ROGUENANITE")) {
                auto* current=unit.mArmy->GetBrain();
                auto* source=current ? current->GetStrategicManager() : nullptr;
                if (source) {
                    if (auto* base=source->FindBase("INITIAL")) base->UnitCompleted(unit);
                }
            }
            if (!alive.Get()) return;
        }
    }
    // Direct spawns have no "being built" debit or resource-value increment.
    if (CountsAsActive(unit)) {
        auto* army=unit.mArmy;
        army->GetStats()->AddBlueprintStat("Units_Active",unit.GetUnitBlueprint(),1);
        army->GetStats()->Add("Units_Active",1);
        army->GetStats()->AddBlueprintStat("Units_History",unit.GetUnitBlueprint(),1);
        army->GetStats()->Add("Units_History",1);
    }
    if (!unit.mUnitVariable.mAbilities.empty()) unit.mVariable.mUnknown116=true;
}
} // namespace Moho
