#include "worldview_native.h"
#include "../src/moho/ConstructionController.h"
#include "../src/moho/MauiEvent.h"
#include "constructqueue_fixture.h"

namespace worldselect {
static void Case(Data& grid,RRuleGameRules* rules,U n) {
    QueuePlan plan{n};
    Native driver(grid,rules);
    driver.Apply(Tray(n));
    ui::ConstructionHost host;
    ui::ConstructionController panel(host);
    auto& unit=driver.units[0];
    unit.mUnitVariable.mAttributes.mBlueprint=unit.mBlueprint->AsUnit();
    if (plan.Current()) panel.builders.try_emplace(&unit,&unit);
    if (plan.Alternate()) unit.mAlternateQueue=std::make_unique<UserCommandQueue>(unit,driver.db);
    auto& queue=plan.Alternate() ? *unit.mAlternateQueue : *unit.mQueue;
    for (U i=0;i<plan.Size();++i) {
        SSTICommandConstantData data;
        data.mId=int(i+100);
        data.mBlueprint=static_cast<RUnitBlueprint*>(rules->AtOrdinal(plan.Blueprint(i)));
        auto& cmd=driver.db.Create(data,true,1);
        cmd.SetType(2,EUnitCommandType(plan.Type(i)));
        cmd.mVariable.mUnknown64=plan.Amount(i);
        queue.Add(cmd,3);
    }
    ui::Scene scene;
    scene.active=scene.visible=true;
    panel.scene=&scene;
    ui::Element button,icon;
    button.name="queue";
    button.selectionIndex=int(plan.Row());
    icon.name=plan.Icon();
    icon.userData=int(plan.Clicked());
    if (plan.HasIcon()) scene.AddLayer(icon);
    MauiEvent event;
    event.keyCode=int(plan.Code());
    event.modifiers=plan.Mods();
    std::printf("%u ",n);
    bool handled=panel.ContextQueue(driver.orders,button,event);
    std::printf("|%u",U(handled));
    for (auto& c:queue.Commands()) std::printf(" %u",U(c.Get()->Count()));
    std::puts("");
}
} // namespace worldselect

int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::BarRecords().c_str());
    catalog.Publish();
    worldselect::Data grid;
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules.get(),i);
}
