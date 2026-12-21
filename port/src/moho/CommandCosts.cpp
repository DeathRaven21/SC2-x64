#include "CommandCosts.h"
#include "CAiBrain.h"
#include "CUnitCommand.h"
#include "CommandControl.h"
#include "CommandQueue.h"
#include "SimArmy.h"
#include "SimEconomy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "WeaponBlueprint.h"

namespace Moho {
namespace {
bool Excluded(const EntityCategory& category,const RUnitBlueprint& target) {    // 0x63d3c0
    return category.mSet.Contains(unsigned(target.mBlueprintOrdinal));
}
RUnitBlueprint* BuildTarget(const CUnitCommand& command) {
    auto ref=gpg::REF_MakeDynamic(command.mConstant.mBlueprint);                // 0x6d8720
    auto result=gpg::REF_UpcastStatic(ref,gpg::RTYPE_Of<RUnitBlueprint>());     // 0x6d8750
    return static_cast<RUnitBlueprint*>(result.mObj);
}

// Admission can reject a build before any economy query. A zero-priced
// teleport bypasses the economy, but a silo with no weapon still checks it.
enum class Charge { Free, Rejected, Required };
Charge Cost(Unit& unit,CUnitCommand& command,SEconValue& cost,bool checking) {
    auto type=command.mVariable.mType;
    switch (type) {
    case UNITCOMMAND_BuildFactory:
    case UNITCOMMAND_BuildMobile: {
        if (checking && unit.mUnitVariable.mFlags68[5]) return Charge::Rejected;
        auto* target=BuildTarget(command);
        if (!target) return Charge::Rejected;
        cost.mEnergy=target->mEconomy.mEnergyValue;
        cost.mMass=target->mEconomy.mMassValue;
        if (!Excluded(unit.GetUnitBlueprint()->mBuild.mExcludedBuildModifiers,*target)) {
            cost.mEnergy=unit.GetAttributes().mValues[21]*cost.mEnergy;          // +0x84
            cost.mMass=unit.GetAttributes().mValues[22]*cost.mMass;              // +0x88
        }
        return Charge::Required;
    }
    case UNITCOMMAND_Jump:
    case UNITCOMMAND_Teleport:
        cost.mEnergy=unit.GetUnitBlueprint()->mGeneral.mMoveEnergyCost;
        return cost.mEnergy!=0 ? Charge::Required : Charge::Free;
    case UNITCOMMAND_BuildSiloNuke:
    case UNITCOMMAND_BuildSiloEMP:
    case UNITCOMMAND_BuildSiloAntiNuke:
    case UNITCOMMAND_BuildSiloRedirectNuke:
        if (auto* silo=unit.mSiloBuild) {
            int slot=type<=UNITCOMMAND_BuildSiloEMP ? 2:1;
            if (checking && silo->Full(slot)) return Charge::Rejected;
            if (auto* weapon=silo->WeaponBlueprint(slot)) {
                cost.mEnergy=weapon->mAmmo.mEnergyCost;
                cost.mMass=weapon->mAmmo.mMassCost;
            }
        }
        return Charge::Required;
    default:
        return Charge::Free;
    }
}
} // namespace

bool CanAffordCommand(Unit* unit,CUnitCommand* command,int count) {
    if (!unit || !command) return false;
    SEconValue cost{};
    auto action=Cost(*unit,*command,cost,true);
    if (action!=Charge::Required) return action==Charge::Free;
    const auto& stored=unit->mArmy->GetEconomy()->mTotals.mValues[0];
    return stored.mEnergy>=float(count)*cost.mEnergy && stored.mMass>=float(count)*cost.mMass;
}

void PayForCommand(Unit& unit,CUnitCommand& command,int count) {
    SEconValue cost{};
    if (Cost(unit,command,cost,false)!=Charge::Required) return;
    SEconValue request{float(count)*cost.mEnergy,float(count)*cost.mMass,0};
    unit.mArmy->GetEconomy()->Take(request);
    if (unit.mArmy->GetBrain()->mCommandSpending)
        unit.mArmy->GetBrain()->mCommandSpending->Record(unit,request);
    command.mVariable.mUnknown6C=cost.mEnergy;
    command.mVariable.mUnknown68=cost.mMass;
    command.mDirty=true;
    command.mUnknown14B=true;
}

bool PayForBuildQueue(CUnitCommandQueue& queue,Unit& unit) {
    auto stored=unit.mArmy->GetEconomy()->mTotals.mValues[0];
    SEconValue request{};
    auto price=[&](const RUnitBlueprint& target,float count) {
        float energy=target.mEconomy.mEnergyValue*count;
        float mass=target.mEconomy.mMassValue*count;
        if (!Excluded(unit.GetUnitBlueprint()->mBuild.mExcludedBuildModifiers,target)) {
            energy*=unit.GetAttributes().mValues[21];
            mass*=unit.GetAttributes().mValues[22];
        }
        return SEconValue{energy,mass,0};
    };

    // Only entries with both cached prices at zero contribute to the debit.
    for (auto& link:queue.mCommands) {
        auto* command=link.Get();
        if (!command) continue;
        auto& data=command->mVariable;
        if (data.mUnknown68!=0 || data.mUnknown6C!=0) continue;
        if (auto* target=BuildTarget(*command)) {
            auto cost=price(*target,float(data.mUnknown60));
            request.mEnergy+=cost.mEnergy;
            request.mMass+=cost.mMass;
        }
    }
    if (!(stored.mEnergy>=request.mEnergy && stored.mMass>=request.mMass)) {
        SetCommandPaused(unit,true);
        return false;
    }
    unit.mArmy->GetEconomy()->Take(request);
    if (unit.mArmy->GetBrain()->mCommandSpending)
        unit.mArmy->GetBrain()->mCommandSpending->Record(unit,request);

    // Re-read the queue after accounting. Refresh even the previously paid
    // commands and store the cost of one item, independent of the count.
    for (auto& link:queue.mCommands) {
        auto* command=link.Get();
        if (!command) continue;
        if (auto* target=BuildTarget(*command)) {
            auto cost=price(*target,1.f);
            command->mVariable.mUnknown6C=cost.mEnergy;
            command->mVariable.mUnknown68=cost.mMass;
            command->mDirty=true;
        }
    }
    return true;
}

void RefundCommand(Unit* unit,CUnitCommand* command) {
    if (!unit || !command || !command->mUnknown14B) return;
    const auto& state=command->mVariable;
    bool build;
    switch (state.mType) {
    case UNITCOMMAND_BuildFactory:
    case UNITCOMMAND_BuildMobile:
        if (state.mUnknown64>0 && (state.mUnknown64!=1 || state.mUnknown60!=1)) return;
        build=true;
        break;
    case UNITCOMMAND_Jump:
    case UNITCOMMAND_Teleport:
        build=false;
        break;
    default:
        return;
    }
    // Separate calls update the consumption and build statistics in order.
    const float energy=state.mUnknown6C,mass=state.mUnknown68;
    if (energy>0) unit->mArmy->GetEconomy()->Refund({energy,0,0},build);
    if (mass>0) unit->mArmy->GetEconomy()->Refund({0,mass,0},build);
}
} // namespace Moho
