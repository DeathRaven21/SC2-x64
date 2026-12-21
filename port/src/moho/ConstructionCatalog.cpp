#include "ConstructionCatalog.h"
#include "UserBuildOptions.h"
#include "gpg/Sort.h"
#include <algorithm>

namespace Moho::ui::construction {
using Tab=ConstructionTab;

bool Category(const RUnitBlueprint& bp,const char* name) {
    return std::find(bp.mCategories.begin(),bp.mCategories.end(),name)!=bp.mCategories.end();
}

bool Accepts(Tab tab,const RUnitBlueprint& bp) {
    switch (tab) {
    case Tab::Units: return !Category(bp,"UPGRADEMODULE") && !Category(bp,"EXPERIMENTAL");
    case Tab::Basic: return Category(bp,"UIBASICSORTCATEGORY");
    case Tab::Advanced: return Category(bp,"UIADVANCEDSORTCATEGORY");
    case Tab::Experimental: return Category(bp,"EXPERIMENTAL") || Category(bp,"EXPERIMENTALFACTORY");
    case Tab::Upgrades: return Category(bp,"UPGRADEMODULE");
    case Tab::Storage: return false;
    default: return true;
    }
}

bool Before(const RUnitBlueprint* a,const RUnitBlueprint* b) {
    return a->mGeneral.mBuildIconSortPriority<b->mGeneral.mBuildIconSortPriority;
}
void Sort(Choices& choices) {
    gpg::Sort(choices.begin(),choices.end(),Before);
}

bool Eligible(const UserUnit& unit,const RRuleGameRules* rules,unsigned focusArmy) {
    auto has=[&](const char* name) { return unit.HasCategory(rules,name); };
    if (has("TRANSPORTATION") || has("PARALLELBUILDER")) return true;
    return ((unit.mId.value>>20)&255u)==focusArmy && (has("ENGINEER") || has("FACTORY")) &&
           !has("RESEARCHSTATION") && !has("INSIGNIFICANTUNIT");
}

// The two PC bars are mutually exclusive. One ineligible unit or a
// second blueprint disqualifies the entire group. Orders for mobile
// engineers and transports use their single-unit panel only.
std::vector<UserUnit*> Builders(UserOrderContext& client) {
    std::vector<UserUnit*> units;
    for (const auto& item:client.Selected()) {
        auto* unit=dynamic_cast<UserUnit*>(item.second.Get());
        if (!unit || !unit->mBlueprint || !Eligible(*unit,client.rules,client.view.army)) return {};
        if (!units.empty() && (units.front()->mBlueprint->mBlueprintId!=unit->mBlueprint->mBlueprintId ||
            unit->HasCategory(client.rules,"ENGINEER") ||
            unit->HasCategory(client.rules,"TRANSPORTATION"))) return {};
        units.push_back(unit);
    }
    return units;
}

Choices Options(UserOrderContext& client,UserUnit* unit) {
    Choices result;
    if (!unit || unit->mUnitVariable.mFlags68[5] || !client.rules) return result;
    unsigned commands=0,toggles=0;
    auto category=BuildOptions(client,unit,commands,toggles);
    auto& set=category.mSet;
    for (unsigned i=set.begin().mPos;i!=set.Max();i=set.GetNext(i))
        if (auto* bp=dynamic_cast<RUnitBlueprint*>(client.rules->AtOrdinal(int(i))))
            result.push_back(bp);
    return result;
}

ConstructionTabs Tabs(const UserUnit& unit,const RRuleGameRules* rules) {
    auto has=[&](const char* name) { return unit.HasCategory(rules,name); };
    if (has("MOBILE") && has("ENGINEER"))
        return {Tab::Basic,Tab::Advanced,Tab::Experimental};
    if (has("MOBILE") && has("AIR") && has("TRANSPORTATION")) return {Tab::Storage};
    if (has("PARALLELBUILDER")) return {Tab::Units,Tab::Storage};
    if (has("STRUCTURE") && has("FACTORY") && !has("EXPERIMENTALFACTORY"))
        return {Tab::Units,Tab::Upgrades};
    if (has("EXPERIMENTALFACTORY")) return {Tab::Experimental};
    return {};
}

const char* Label(Tab tab) {
    switch (tab) {
    case Tab::Basic: return "basic_units";
    case Tab::Advanced: return "advanced_units";
    case Tab::Experimental: return "experimentals";
    case Tab::Units: return "units";
    case Tab::Storage: return "storage";
    case Tab::Upgrades: return "upgrades";
    default: return "";
    }
}
} // namespace Moho::ui::construction
