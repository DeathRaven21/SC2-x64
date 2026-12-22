#include "worldview_native.h"
#include "../src/moho/ConstructionController.h"
#include "constructtick_fixture.h"

namespace worldselect {
static void Case(Data& grid,RRuleGameRules* rules,U n) {
    TickPlan plan(n);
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
        unit.mFlag220=plan.Repeat(n,i);
        unit.mFlag221=plan.Pause(n,i);
        if (i==plan.count) break;
        driver.view.selected.try_emplace(i+12,&unit);
    }
    auto& client=driver.orders;
    if (plan.point) client.cursorTarget.Set(units+plan.count);
    panel.RefreshBuilders(client);
    ui::Scene scene;
    ui::Element controls[5];
    scene.active=scene.visible=true;
    for (unsigned i=0;i<5;++i) {
        auto& c=controls[i];
        c.name=indicators[i];
        c.visible=(n>>i)&1;
        c.checked=(n>>(i+1))&1;
        c.enabled=n%5!=i;
        c.buttonState=(i+n)%3;
        c.id=i;
        scene.AddLayer(c);
    }
    driver.army.mValues17C[2]=plan.limit;
    driver.army.mValues17C[3]=plan.used;
    panel.scene=plan.attached?&scene:nullptr;
    panel.unitCap=plan.cap?controls+4:nullptr;
    panel.pending=true;
    panel.active=plan.active;
    host.radio.texture=[](ui::Element& item,unsigned image) { Texture(item.id,image); };
    host.radio.dispatch=[](ui::Element& item,const MauiEvent& e) { Radio(item.id,U(e.type));return true; };
    std::printf("%u",n);
    panel.Update(client,{[&] { Queue(panel.pending,panel.active); },
        [](ui::Element&,const std::string& s) { Label(s.c_str()); },Tip});
    for (auto& c:controls) Control(c.visible,c.checked);
    std::printf(" %u%u\n",panel.pending,panel.active);
}
} // namespace worldselect

int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::TickRecords().c_str());
    catalog.Publish();
    worldselect::Data grid;
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules.get(),i);
}
