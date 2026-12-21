#include "CommandEdits.h"
#include "CategoryMap.h"
#include "CommandCosts.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "gpg/Str.h"

namespace Moho {
namespace {
bool SameId(const std::string& a,const std::string& b) {
    return gpg::STR_ToLower(a.c_str())==gpg::STR_ToLower(b.c_str());
}
} // namespace

void ConsumeCompletedOrder(Unit& unit,CUnitCommand& order) {
    auto& data=order.mVariable;
    if (data.mUnknown64>1) DecreaseCommandCount(&order,1);
    else if (unit.mUnitVariable.mFlags68[8] && order.IsNonModuleFactoryBuild()) {
        data.mUnknown64=data.mUnknown60;
        order.mDirty=true;
        unit.mCommandQueue->Rotate(order);
    } else unit.mCommandQueue->Remove(order);
}

void RecheckBuildQueue(CUnitCommandQueue& queue) {
    Unit* unit=queue.mUnit;
    if (!unit || !unit->mArmy) return;
    auto* current=unit->GetUnitBlueprint();
    if (!current) return;
    auto allowed=[&](const RUnitBlueprint& bp) {
        auto& available=unit->mArmy->mVariable.mCategories[0];
        return (available*bp.mEconomy.mBuildable)-unit->GetAttributes().mCategory;
    };
    auto buildable=allowed(*current);
    std::vector<CUnitCommand*> remove;
    for (auto& entry:queue.mCommands) {
        auto* command=entry.Get();
        if (!command) continue;
        auto* bp=command->mConstant.mBlueprint;
        switch (command->mVariable.mType) {
        case UNITCOMMAND_BuildFactory:
        case UNITCOMMAND_BuildMobile:
            if (!bp || !buildable.mSet.Contains(unsigned(bp->mBlueprintOrdinal)))
                remove.push_back(command);
            break;
        case UNITCOMMAND_Upgrade: {
            auto* next=bp ? bp->AsUnit() : nullptr;
            if (next) {
                const auto& seed=next->mGeneral.mSeedUnit.mName;
                if (seed.empty() ? SameId(current->mGeneral.mUpgradesTo.mName,next->mBlueprintId)
                                 : SameId(current->mBlueprintId,seed)) {
                    current=next;
                    MergeCategory(buildable,allowed(*current));
                    break;
                }
            }
            remove.push_back(command);
            break;
        }
        default: break;
        }
    }
    for (auto* command:remove) {
        DetachCommand(*command,unit,queue.mCommands);
        queue.mDirty=true;
    }
}

void IncreaseCommandCount(CUnitCommand* command,int count) {
    if (!command || count<=0 || command->mVariable.mType!=UNITCOMMAND_BuildFactory) return;
    auto& data=command->mVariable;
    // The original adds the delta once for every participating unit.
    for (size_t i=0;i<command->mUnits.mMembers.size();++i) {
        data.mUnknown64=int(unsigned(data.mUnknown64)+unsigned(count));
        if (data.mUnknown64>data.mUnknown60) data.mUnknown60=data.mUnknown64;
        command->mDirty=true;
    }
}

void DecreaseCommandCount(CUnitCommand* command,int count) {
    if (!command) return;
    auto& data=command->mVariable;
    auto type=data.mType;
    int remaining=0;
    if (count>0) {
        remaining=int(unsigned(data.mUnknown64)-unsigned(count));
        if (remaining<0) remaining=0;
        count=int(unsigned(data.mUnknown64)-unsigned(remaining));
    }
    data.mUnknown64=remaining;
    command->mDirty=true;
    if (remaining) {
        if (count>0 && type==UNITCOMMAND_BuildFactory)
            for (auto* e:command->mUnits.mMembers) RefundCommand(e->AsUnit(),command);
        return;
    }
    // Removing from a queue also updates the command's participant set.
    auto members=command->mUnits.mMembers;
    for (auto* e:members) {
        auto* unit=e ? e->AsUnit() : nullptr;
        if (!unit) continue;
        auto* primary=unit->mCommandQueue;
        if (primary && primary->Remove(*command)) {
            if (type==UNITCOMMAND_Upgrade) RecheckBuildQueue(*primary);
            if (type==UNITCOMMAND_Upgrade || type==UNITCOMMAND_BuildFactory)
                unit->mVariable.mUnknown116=true;
        } else if (auto* other=unit->mAlternateQueue) other->Remove(*command);
    }
}

void SetCommandTarget(CUnitCommand& command,const SCommandTarget& target) {
    command.mTarget=target;
    command.mVariable.mTarget=command.mTarget.Snapshot();
    command.mDirty=true;
    command.NotifyListeners();
}
} // namespace Moho
