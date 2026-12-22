#pragma once
#include "ArmyVariableData.h"
#include "CategoryMap.h"
#include "GameRules.h"
#include "UnitBlueprint.h"
#include "UserOrder.h"
#include <list>
#include <stdexcept>

namespace Moho {
using QueuedUpgradeList=std::list<const RUnitBlueprint*>;

inline void CheckQueuedUpgradeCount(std::size_t n) {                            // 0xabe130
    if (n>=0x3fffffffu) throw std::length_error("list<T> too long");
}

// 0xab7c00 returns borrowed blueprint pointers, in command order, including
// duplicates. A later modification to the command queue leaves this list intact.
inline QueuedUpgradeList QueuedUpgrades(const UserUnit& unit) {
    QueuedUpgradeList upgrades;
    if (!unit.mQueue) return upgrades;
    for (const auto& link:unit.mQueue->Commands()) {
        auto* order=link.Get();
        if (!order || order->Type()!=UNITCOMMAND_Upgrade) continue;
        auto* next=order->mConstant.mBlueprint;
        auto* upgrade=next ? next->AsUnit():nullptr;
        if (!upgrade) continue;
        CheckQueuedUpgradeCount(upgrades.size());
        upgrades.push_back(upgrade);
    }
    return upgrades;
}

// Only the last queued upgrade contributes its build list. The blueprint
// name category rules out the upgrade itself (0xab7c00, 0xa3f440).
inline EntityCategory BuildOptions(UserOrderContext& client,UserUnit* unit,unsigned& commands,unsigned& toggles) {
    EntityCategory result;
    result.mHelper.mRules=client.rules;
    if (!unit) return result;
    auto& attrs=unit->mUnitVariable.mAttributes;
    if (!attrs.mBlueprint) return result;
    commands|=unsigned(attrs.mCommandCaps);
    toggles|=unsigned(attrs.mToggleCaps);
    auto army=(unit->mId.value>>20)&255;
    auto* bp=unit->mBlueprint ? unit->mBlueprint->AsUnit() : nullptr;
    if (!bp || army>=client.armies.size() || !client.armies[army]) return result;
    auto& allowed=client.armies[army]->mCategories[1];
    auto choices=[&](const RUnitBlueprint& source) {
        return source.mEconomy.mBuildable*allowed-attrs.mCategory;
    };
    MergeCategory(result,choices(*bp));
    for (auto* upgrade:QueuedUpgrades(*unit)) {
        result=choices(*upgrade);
        result-=client.rules->LookupCategory(upgrade->mBlueprintId.c_str());
    }
    return result;
}
} // namespace Moho
