#pragma once
#include "rulecategories_fixture.h"
#include "../src/moho/GameRulesImpl.h"
#include "../src/moho/UnitBlueprint.h"

namespace rulecategories {
using namespace Moho;
struct Fixture {
    ScriptState vm;
    RRuleGameRulesImpl rules{vm.Get()};
    RUnitBlueprint target{"target",&rules};
    void Add(const std::string& id,const Names& categories,const char* group) {
        auto bp=std::make_unique<RUnitBlueprint>(id,&rules);
        bp->mCategories=categories;
        auto& item=*bp;
        rules.mBlueprints.push_back(std::move(bp));
        rules.IndexEntity(item,group);
    }
    void Show(const EntityCategory& cat) {
        auto& v=cat.mSet.mWords;
        Trace(cat.mHelper.mRules==&rules,cat.mSet.mFirstWord,v.begin(),unsigned(v.size()));
    }
    void Lookup(const char* value) { Show(rules.LookupCategory(value)); }
    void Parse(const char* value) { Show(rules.ParseCategory(value)); }
    void Apply(const Names& build,const Names& exclude) {
        target.mEconomy.mBuildableCategory=build;
        target.mBuild.mBuildModifiersExclusionCategory=exclude;
        rules.ApplyUnitCategories(target);
        Show(target.mEconomy.mBuildable);
        Show(target.mBuild.mExcludedBuildModifiers);
    }
};
}
