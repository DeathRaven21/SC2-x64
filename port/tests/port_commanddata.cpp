#include "worldview_native.h"
#include "../src/moho/UserOrderLua.h"
#include "../src/moho/CategoryLua.h"
#include "commanddata_fixture.h"

namespace worldselect {
static void SetCategory(EntityCategory& cat,RRuleGameRules* rules,U mask) {
    cat=EntityCategory{};
    cat.mHelper.mRules=rules;
    for (U i=0;i<8;++i) if ((mask>>i)&1) cat.mSet.Add(i);
}
static void Case(Data& grid,RRuleGameRules* rules,U n) {
    CapPlan plan(n);
    ScriptState ui;
    auto* L=ui.Get();
    Native driver(grid,rules);
    driver.Apply(plan.p);
    driver.view.lua=L;
    LuaInitGroups groups;
    CategoryLuaBindings categories(groups);
    UserOrderLuaBindings bindings(groups,driver.orders);
    groups.core.Apply(L);
    if (lua_gettop(L)!=1 || !lua_isnil(L,-1)) std::abort();
    lua_pop(L,1);
    groups.user.Apply(L);
    if (ui.Run(initialize,"@setup")) std::abort();
    for (U i=0;i<4;++i) {
        auto* bp=driver.commands[i]->mConstant.mBlueprint->AsUnit();
        SetCategory(bp->mEconomy.mBuildable,rules,plan.build[i]);
    }
    SetCategory(driver.army.mCategories[1],rules,plan.army);
    auto attach=[&](UserUnit& unit,const char* name) {
        int top=lua_gettop(L);
        lua_getglobal(L,name);
        if (!unit.Attach(LuaObject(L,-1))) std::abort();
        lua_settop(L,top);
    };
    for (U i=0;i<3;++i) {
        auto& unit=driver.units[i];
        auto& attrs=unit.mUnitVariable.mAttributes;
        attrs.mBlueprint=plan.available[i] ? unit.mBlueprint->AsUnit() : nullptr;
        SetCategory(attrs.mCategory,rules,plan.blocked[i]);
        attrs.mCommandCaps=ERuleBPUnitCommandCaps(plan.commands[i]);
        attrs.mToggleCaps=ERuleBPUnitToggleCaps(plan.toggles[i]);
        attach(unit,i==0?"a":i==1?"b":"c");
    }
    {
        UserUnit expired;
        attach(expired,"expired");
    }
    if (ui.Run(Query(n).c_str(),"@capabilities")) {
        std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
        std::abort();
    }
    lua_getglobal(L,"result");
    std::printf("%u %s\n",n,lua_tostring(L,-1));
    lua_pop(L,1);
    if (lua_gettop(L)) std::abort();
}
} // namespace worldselect

int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::dispatchRecords);
    catalog.Publish();
    worldselect::Data grid;
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules.get(),i);
}
