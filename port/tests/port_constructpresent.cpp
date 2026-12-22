#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}
#include "worldview_native.h"
#include "../src/moho/ConstructionController.h"
#include "constructpresent_fixture.h"

namespace worldselect {
static void Case(lua_State* L,Data& grid,RRuleGameRules* rules,U n) {
    PresentPlan plan(n);
    UserUnit units[25];
    Native driver(grid,rules);
    driver.view.army=plan.focus;
    ui::ConstructionHost host;
    host.controller=plan.pad;
    ui::ConstructionController panel(host);
    for (U i=0;i<=plan.count;++i) {
        U ordinal=i==plan.count?(n/5)%10:plan.ordinal[i];
        auto* bp=static_cast<RUnitBlueprint*>(rules->AtOrdinal(ordinal));
        auto& unit=units[i];
        unit.mId={i+12};
        unit.mBlueprint=bp;
        unit.mUnitVariable.mAttributes.mBlueprint=bp;
        if (i==plan.count) break;
        driver.view.selected.try_emplace(i+12,&unit);
    }
    auto unitId=[](UserUnit* u) { return u?u->mId.value:0u; };
    auto& client=driver.orders;
    if (plan.point) client.cursorTarget.Set(units+plan.count);
    ui::Scene scene;
    ui::Element first;
    scene.visible=plan.held;
    scene.active=true;
    first.name="rb_tab_1";
    scene.AddLayer(first);
    panel.scene=plan.attached?&scene:nullptr;
    panel.active=plan.held;
    panel.offset=7;
    host.hidden=plan.hidden;
    host.lua=L;
    host.radio.dispatch=[](ui::Element& item,const MauiEvent& e) {
        Radio(item.checked,U(e.type)==21);
        return true;
    };
    ui::ConstructionController::Presentation view{
        Tabs,
        [&](UserUnit* unit) { Strip(unitId(unit),panel.offset); },
        Hotkeys,
        [&](UserUnit* unit,unsigned offset) { Radial(unitId(unit),offset);return plan.accepted; },
        [&](unsigned step,UserUnit* unit) { Cycle(unitId(unit),step); }
    };
    client.allowEndMode=[&](bool stop) {
        if (!stop) std::abort();
        Submit(driver.Mask(panel.builders));
        return false;
    };
    std::printf("%u",n);
    auto report=[&] {
        Snapshot(driver.Mask(panel.builders),unitId(dynamic_cast<UserUnit*>(panel.selected.Get())),
                 panel.active,scene.visible,panel.offset);
    };
    auto selection=client.Selected();
    panel.SelectionChanged(client,selection,view);
    report();
    panel.offset=9;
    panel.SelectionChanged(client,selection,view);
    report();
    if (plan.forced || panel.CurrentBuilder(client) || panel.HoverBuilder(client)) {
        panel.Present(client,plan.forced?units+plan.count:nullptr,view);
        report();
    }
    panel.SelectionChanged(client,{},view);
    report();
    std::puts("");

}
} // namespace worldselect

int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::BarRecords().c_str());
    catalog.Publish();
    Moho::ScriptState vm;
    lua_pushcfunction(vm.Get(),[](lua_State*) { worldselect::Reset();return 0; });
    lua_setglobal(vm.Get(),"OnReset");
    if (vm.Run("function import(path) return { ResetBuildMode=OnReset } end","@fixture")) return 3;
    worldselect::Data grid;
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) worldselect::Case(vm.Get(),grid,catalog.rules.get(),i);
}
