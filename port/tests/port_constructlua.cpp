#include "worldview_native.h"
#include "../src/moho/ConstructionInput.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/ConstructionLua.h"
#include "../src/moho/SpatialTree.h"
#include "constructlua_fixture.h"
extern "C" {
#include <lua.h>
}

namespace worldselect {
static void Read(UserCommandQueue* queue) {
    if (!queue) { Show(0);return; }
    Show(U(queue->Commands().size()));
    for (auto& cmd:queue->Commands()) {
        Show(cmd.Get()->mConstant.mId);
        Show(cmd.Get()->Count());
    }
}
static void Case(Data& grid,RRuleGameRules* rules,ScriptState& vm,ui::ConstructionLuaHost& context,U n) {
    LuaPlan plan{n};
    const auto setup=plan.Setup();
    Native driver(grid,rules);
    driver.Apply(setup);
    driver.view.lua=vm.Get();
    driver.view.army=0;
    auto& client=driver.orders;
    client.onIssued=[](const auto& units,const SUnitCommand&,bool) {
        Show(0xc01);
        for (auto* unit:units) Show(unit->mId.value);
    };
    ui::ConstructionHost host;
    host.controller=plan.Pad();
    ui::ConstructionController panel(host);
    SpatialTree tree;
    SpatialTreeEntry links[3];
    for (U i=0;i<3;++i) {
        auto& unit=driver.units[i];
        unit.mUnitVariable.mAttributes.mBlueprint=unit.mBlueprint->AsUnit();
        unit.mFlag221=plan.Checked(i);
        links[i].Attach(tree,&unit,0x100);
    }
    panel.active=plan.Active();
    panel.tab=ui::ConstructionTab(1);
    panel.RefreshBuilders(client);
    auto* bp=static_cast<RUnitBlueprint*>(rules->AtOrdinal(10));
    bp->mPhysics.mMotionType=ERuleBPUnitMovementType(plan.Placement()?0:1);
    ui::Scene scene;
    ui::Element controls[8],items[10];
    panel.scene=&scene;
    scene.active=scene.visible=true;
    for (U i=0;i<8;++i) {
        auto& c=controls[i];
        c.name=plan.Name(i);
        c.visible=plan.Visible(i);
        c.checked=plan.Checked(i);
        c.enabled=true;
        c.userData=int(plan.Id(i));
        if (plan.Included(i)) scene.AddLayer(c);
    }
    // Populate the synthetic bar's slot payloads exactly like the paired
    // scene, without a device or a texture loader.
    ui::ConstructionBar external;
    auto& bar=(n&1)?external:panel.bar;
    auto& slots=const_cast<ui::ConstructionController::BuildSlots&>(bar.Slots());
    for (U i=0;i<10;++i) {
        items[i].name="buildbar_slot"+std::to_string(i+1);
        slots[i].blueprint=plan.Match(i)?bp:nullptr;
        if (plan.Present(i)) scene.AddLayer(items[i]);
    }
    host.radio.texture=[](ui::Element& item,unsigned image) { Texture(U(item.userData),image); };
    host.radio.dispatch=[](ui::Element& item,const MauiEvent& e) { Radio(U(item.userData),U(e.type));return true; };
    ui::ConstructionInput input(panel,client);
    input.radial.updates.world=&tree;
    input.radial.updates.queue=[] { Show(0xff1); };
    input.presentation.strip=[](UserUnit*) { Show(0xff2); };
    input.presentation.hotkeys=[] { Show(0xff3); };
    input.feedback.sound=Sound;
    context={&input,(n&1)?&external:nullptr};
    std::printf("%u ",n);
    if (vm.Run(plan.Calls().c_str(),"@calls")) std::abort();
    driver.view.army=plan.Focus()?0:-1;
    if (!plan.PresentArmy()) client.armies[0]=nullptr;
    if (vm.Run(plan.Pause().c_str(),"@pause")) std::abort();
    driver.view.army=0;
    client.armies[0]=&driver.army;
    if (vm.Run(plan.Build().c_str(),"@build")) std::abort();
    for (auto& c:controls) Control(c.visible,c.checked);
    for (auto& u:driver.units) {
        Show(u.mFlag221);
        Read(u.mQueue.get());
    }
    auto* L=vm.Get();
    if (lua_gettop(L)) std::abort();
    lua_getglobal(L,"result");
    Report(driver.Mask(client.builders),U(panel.tab),lua_tostring(L,-1));
    lua_pop(L,1);
    context={};
}
} // namespace worldselect

int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::TickRecords().c_str());
    catalog.Publish();
    Moho::LuaInitGroups groups;
    Moho::ui::ConstructionLuaHost context;
    Moho::ui::ConstructionBindings bindings(groups,&context);
    for (auto* f=groups.user.First();f;f=f->Next())
        std::printf("%s %s %s\n",f->Name(),f->Category(),f->Help());
    Moho::ScriptState vm;
    groups.user.Apply(vm.Get());
    if (vm.Run(worldselect::commandMode,"@fixture")) return 3;
    worldselect::Data grid;
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules.get(),vm,context,i);
    if (vm.Run("assert(UIIsConstructionEnabled()==false and UIGetSelectedConstructionTabIndex()==-1) "
               "UIPauseConstructionUnit() UIPauseAllConstructionUnits() UIUnPauseAllConstructionUnits() "
               "UIBuildUnit('product10') UIConstructionOnQueueChanged() UIShowConstructionKeyBindings() "
               "UISelectConstructionTab(1)","@detached")) return 4;
}
