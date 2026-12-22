#include "worldview_native.h"
#include "../src/moho/ConstructionInput.h"
#include "../src/moho/ScriptState.h"
#include "constructinput_fixture.h"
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
static void Case(Data& grid,RRuleGameRules* rules,ScriptState& vm,U n) {
    BuildInputPlan plan{n};
    const auto setup=plan.Setup();
    Native driver(grid,rules);
    driver.Apply(setup);
    driver.view.lua=vm.Get();
    driver.view.army=0;
    if (vm.Run("result=''","@fixture")) std::abort();
    auto& client=driver.orders;
    client.onIssued=[](const auto& units,const SUnitCommand&,bool) {
        Show(0xc01);
        for (auto* unit:units) Show(unit->mId.value);
    };
    ui::ConstructionHost host;
    host.controller=plan.Pad();
    ui::ConstructionController panel(host);
    if (plan.Storage()) panel.tab=ui::ConstructionTab::Storage;
    for (U i=0;i<3;++i) {
        auto& unit=driver.units[i];
        auto* builder=unit.mBlueprint->AsUnit();
        builder->mBuild.mBuildSingle=plan.Single(setup.units[i].category);
        unit.mUnitVariable.mAttributes.mBlueprint=builder;
        if (plan.Alternate(i)) unit.mAlternateQueue=std::make_unique<UserCommandQueue>(unit,driver.db);
        if (plan.Module(i)) {
            auto& upgrades=unit.mUnitVariable.mUpgrades;
            UnitUpgrade entry{plan.Locked(i),"MoDuLe"};
            upgrades.InsertRange(upgrades.end(),&entry,&entry+1);
        }
    }
    if (plan.Current()) panel.builders.try_emplace(driver.units,driver.units);
    auto* bp=static_cast<RUnitBlueprint*>(rules->AtOrdinal(plan.Target()));
    bp->mPhysics.mMotionType=ERuleBPUnitMovementType(plan.Motion());
    ui::Scene scene;
    ui::Element controls[10],mark,box;
    panel.scene=&scene;
    panel.iconDirectory="wheel";
    for (U i=0;i<10;++i) {
        auto& c=controls[i];
        c.name="buildbar_slot"+std::to_string(i+1);
        c.selectionIndex=int(plan.Index());
        c.kind=plan.Button()?ui::Kind::Button:ui::Kind::Image;
        c.id=i;
        if (plan.Present(i)) scene.AddLayer(c);
    }
    std::string suffix=std::to_string(plan.Index()+1);
    mark.name="addon_checkmark_"+suffix;
    box.name="addon_checkbox_"+suffix;
    box.visible=false;
    scene.AddLayer(mark);scene.AddLayer(box);
    bool tip=true;
    ui::construction::BuildFeedback feedback;
    feedback.sound=Sound;
    feedback.hideTip=[&] { tip=false; };
    feedback.refresh=[](ui::Element& e) { Changed(e.id); };
    auto& unit=driver.units[0];
    auto& queue=unit.mAlternateQueue?*unit.mAlternateQueue:*unit.mQueue;
    for (U i=0;i<plan.Count();++i) {
        SSTICommandConstantData data;
        data.mId=int(i+100);
        data.mBlueprint=plan.Other(i)?static_cast<RUnitBlueprint*>(rules->AtOrdinal(0)):bp;
        auto& cmd=driver.db.Create(data,true,1);
        cmd.SetType(2,EUnitCommandType(plan.Type(i)));
        cmd.mVariable.mUnknown64=plan.Amount(i);
        queue.Add(cmd,3);
    }
    std::printf("%u ",n);
    WorldOrderServices services;
    ui::ConstructionInput input(panel,client);
    input.services=&services;
    input.radial.updates.queue=[] { Show(0xff1); };
    input.presentation.strip=[](UserUnit*) { Show(0xff2); };
    input.feedback=feedback;
    MauiEvent event;
    event.type=EMauiEventType(plan.Event());
    event.keyCode=int(plan.Code());
    event.button=EMauiJoystickButton(plan.ButtonCode());
    event.modifiers=plan.Mods();
    Show(input.Build(controls[plan.Slot()],plan.Missing()?nullptr:bp,event));
    Show(driver.Mask(client.builders));
    for (auto& u:driver.units) { Read(u.mQueue.get());Read(u.mAlternateQueue.get()); }
    for (auto& c:controls) State(c.enabled,c.style.textures[0].c_str());
    auto* L=vm.Get();
    if (lua_gettop(L)) std::abort();
    lua_getglobal(L,"result");
    Labels(tip,box.visible,mark.style.textures[0].c_str(),lua_tostring(L,-1));
    lua_pop(L,1);
}
} // namespace worldselect

int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::BuildRecords().c_str());
    catalog.Publish();
    Moho::ScriptState vm;
    if (vm.Run(worldselect::commandMode,"@fixture")) return 3;
    worldselect::Data grid;
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules.get(),vm,i);
}
