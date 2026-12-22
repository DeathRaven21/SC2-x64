#include "worldview_native.h"
#include "../src/moho/ConstructionController.h"
#include "../src/moho/ScriptState.h"
#include "constructorder_fixture.h"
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
    OrderPlan plan{n};
    const auto setup=plan.Setup();
    Native driver(grid,rules);
    driver.Apply(setup);
    driver.view.lua=vm.Get();
    if (vm.Run("result=''","@fixture")) std::abort();
    auto& client=driver.orders;
    client.onIssued=[](const auto& units,const SUnitCommand&,bool) {
        Show(0xc01);
        for (auto* unit:units) Show(unit->mId.value);
    };
    ui::ConstructionHost host;
    ui::ConstructionController panel(host);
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
    ui::ConstructionController::BuildSlots slots{};
    for (U i=0;i<10;++i) {
        auto& c=controls[i];
        c.name="buildbar_slot"+std::to_string(i+1);
        c.selectionIndex=int(plan.Index());
        c.kind=plan.Button()?ui::Kind::Button:ui::Kind::Image;
        c.id=i;
        slots[i].blueprint=plan.Match(i)?bp:nullptr;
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
    std::printf("%u ",n);
    auto selection=client.Selected();
    if (plan.Wrapper()) panel.BuildSlot(client,selection,bp,plan.Quantity(),slots,feedback);
    else panel.Construct(client,selection,plan.Missing()?nullptr:bp,
                         plan.NoControl()?nullptr:controls+plan.Slot(),plan.Quantity(),feedback);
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
