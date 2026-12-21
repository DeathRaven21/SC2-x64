#include "UnitTransfer.h"
#include "AiTransport.h"
#include "ArmyStats.h"
#include "CAiBrain.h"
#include "DrawBounds.h"
#include "EntityRuntime.h"
#include "EntityScript.h"
#include "NavigationIndex.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimSpawn.h"
#include "Unit.h"
#include "UnitAttachment.h"
#include "UnitBlueprint.h"
#include "UnitGifts.h"
#include "UnitLifecycle.h"
#include <stdexcept>
#include <vector>

namespace Moho {
namespace {
struct Cargo {
    Unit* unit;
    int parentBone,childBone;
};

void RegisterTransfer(SimArmy& from,SimArmy& to,const RUnitBlueprintEconomy& cost) {
    if (auto* lost=from.GetStats()) {
        lost->CachedFloat("Units_MassValue_Lost")->Add(cost.mMassValue);
        lost->CachedFloat("Units_EnergyValue_Lost")->Add(cost.mEnergyValue);
    }
    if (auto* gained=to.GetStats()) {
        gained->CachedFloat("Enemies_MassValue_Destroyed")->Add(cost.mMassValue);
        gained->CachedFloat("Enemies_EnergyValue_Destroyed")->Add(cost.mEnergyValue);
    }
}
} // namespace

Unit* ChangeUnitArmy(Sim& sim,Unit* old,SimArmy& army) {
    if (!old || old->IsDead() || old->IsDestroyed()) return nullptr;
    if (!sim.mSpawn) throw std::logic_error("unit transfer requires a spawn service");

    std::vector<Unit*> stored;
    std::vector<Cargo> attached;
    if (auto* carrier=old->mTransport) {
        // Empty storage first, then transfer the released units in set order.
        auto inventory=carrier->Stored();
        for (auto* item:inventory.mMembers) {
            auto* unit=item->AsUnit();
            carrier->LaunchFromStorage(*unit);
            stored.push_back(unit);
        }
        for (auto*& unit:stored) unit=ChangeUnitArmy(sim,unit,army);
        for (const auto& link:EntityChildren(*old)) {
            auto* e=link.Get();
            auto* unit=e ? e->AsUnit():nullptr;
            if (unit && unit->HasUnitMotion() && !unit->IsDead() && !unit->IsDestroyed())
                attached.push_back({unit,unit->mParentBone,unit->mBone});
        }
        for (auto& cargo:attached) {
            DetachUnit(*cargo.unit,*old,true,false);
            cargo.unit->mUnit77C.Set(nullptr);
        }
        for (auto& cargo:attached) cargo.unit=ChangeUnitArmy(sim,cargo.unit,army);
    }

    old->RemovePathBlocker();
    if (auto* agent=old->mNavigationAgent) NavigationPlanner::Unregister(*agent);
    SUnitCreationData data(army,*old->GetUnitBlueprint(),old->GetTransform(),
                           int(old->mVariable.mLayer),nullptr,true);
    data.mFlag25=true;
    auto* next=sim.mSpawn->CreateUnit(data,false);
    if (!next) {
        if (!army.IgnoreUnitCap())
            if (auto* brain=army.GetBrain()) CallEntityMethod(*brain,"OnFailedUnitTransfer");
        return nullptr;
    }
    auto& previous=*old->mArmy;
    float health=old->mVariable.mUnknown1C[0];
    if (health<next->mVariable.mUnknown1C[0]) next->SetHealth(health);
    next->mUnitVariable.mUnknown78[0]=old->mUnitVariable.mUnknown78[0];
    // 0x879b64 reads the original owner's research before awarding experience.
    previous.ApplyAllResearchToUnit(next);
    next->AwardExperience(int(old->mUnitVariable.mUnknown18));
    if (!old->GetUnitBlueprint()->mUpgrades.empty()) GiveUnitUpgrades(*old,*next);
    if (next->mTransport) {
        for (auto* unit:stored) if (unit) next->mTransport->AddToStorage(*unit);
        for (auto& cargo:attached) {
            auto* unit=cargo.unit;
            if (!unit) continue;
            AttachUnit(*unit,*next,cargo.parentBone,cargo.childBone,{{1,0,0,0},{}});
            next->mTransport->Reserve(*unit,cargo.parentBone);
            if (next->mTransport)
                if (auto* pose=next->CurrentPose())
                    if (auto* bone=pose->SourceBone(cargo.parentBone))
                        CallEntityMethod(*next,"OnTransportAttach",bone->name.c_str(),unit->Table());
        }
    }
    if (!next->HasUnitMotion() && old->mLifecycle) old->mLifecycle->mFootprintMarked=false;
    RegisterTransfer(previous,army,old->GetUnitBlueprint()->mEconomy);
    MarkDestroyed(*old);
    return next;
}
} // namespace Moho
