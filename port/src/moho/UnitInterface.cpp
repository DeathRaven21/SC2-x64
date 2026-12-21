#include "IUnit.h"
#include "AiNavigator.h"
#include "StatValues.h"
#include "Unit.h"
#include "UserUnit.h"

namespace Moho {
Unit* IUnit::AsUnit() { return dynamic_cast<Unit*>(this); }
const Unit* IUnit::AsUnit() const { return dynamic_cast<const Unit*>(this); }
UserUnit* IUnit::AsUserUnit() { return dynamic_cast<UserUnit*>(this); }       // 0xabe890
const UserUnit* IUnit::AsUserUnit() const {                                    // 0xabe8a0
    return dynamic_cast<const UserUnit*>(this);
}
NavigationAgent* IUnit::GetNavigationAgent() const {
    auto* unit=AsUnit();
    return unit ? unit->mNavigationAgent:nullptr;
}
bool IUnit::IsNavigatorIdle() const {
    auto* unit=AsUnit();
    if (!unit) return false;                                                  // 0xab5200
    return !unit->mNavigator || unit->mNavigator->GetStatus()==AINAVSTATUS_Idle;
}

namespace {
Stats<StatItem>* StatTree(const IUnit& source) {
    if (auto* unit=source.AsUnit()) return unit->mUnitConstant.mStats.get();
    if (auto* user=source.AsUserUnit()) return user->mUnitConstant.mStats.get();
    return nullptr;
}
} // namespace

// The creating slots discard the extra stack argument in both tables.
// The typed lookups only assign a type when creating a new leaf.
StatItem* IUnit::FindStat(const char* path) const {                            // 0xab52f0
    auto* tree=StatTree(*this);
    return tree ? tree->GetItem(path,false):nullptr;
}
StatItem* IUnit::GetStat(const char* path) const {                             // 0xab5310
    auto* tree=StatTree(*this);
    return tree ? tree->GetItem(path,true):nullptr;
}
StatItem* IUnit::GetFloatStat(const char* path) const {                        // 0xab5330
    auto* tree=StatTree(*this);
    return tree ? Moho::GetFloatStat(*tree,path):nullptr;
}
StatItem* IUnit::GetStringStat(const char* path) const {                       // 0xab5350
    auto* tree=StatTree(*this);
    return tree ? Moho::GetStringStat(*tree,path):nullptr;
}
} // namespace Moho
