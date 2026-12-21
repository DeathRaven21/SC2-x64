#include "GameRulesImpl.h"
#include "UnitBlueprint.h"

namespace Moho {
void RRuleGameRulesImpl::IndexEntity(const REntityBlueprint& bp,const char* group) { // 0x5ad700
    for (const auto& name:bp.mCategories) mCategories.Add(name,bp);
    if (group) mCategories.Add(group,bp);
    mCategories.Add(bp.mBlueprintId,bp);
}

void RRuleGameRulesImpl::ApplyUnitCategories(RUnitBlueprint& unit) {           // 0x5b4a80
    for (const auto& expression:unit.mEconomy.mBuildableCategory)
        MergeCategory(unit.mEconomy.mBuildable,ParseCategory(expression.c_str()));
    for (const auto& expression:unit.mBuild.mBuildModifiersExclusionCategory)
        MergeCategory(unit.mBuild.mExcludedBuildModifiers,ParseCategory(expression.c_str()));
}

const EntityCategory& RRuleGameRulesImpl::LookupCategory(const char* name) const { // 0x5b6f90
    return mCategories.Lookup(name);
}
EntityCategory RRuleGameRulesImpl::ParseCategory(const char* expression) {     // 0x5b7040
    return mCategories.Parse(expression);
}
} // namespace Moho
