#include "worldview_native.h"
#include "../src/moho/ConstructionInput.h"
#include "../src/moho/SpatialTree.h"
#include "constructtick_fixture.h"

namespace worldselect {
static void Case(Data& grid,RRuleGameRules* rules,U n) {
    TickPlan plan(n);
    UserUnit units[25];
    SpatialTree tree;
    SpatialTreeEntry links[25];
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
        if (i<plan.count || plan.point) links[i].Attach(tree,&unit,0x100);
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
    panel.scene=&scene;
    host.radio.texture=[](ui::Element& item,unsigned image) { Texture(item.id,image); };
    host.radio.dispatch=[](ui::Element& item,const MauiEvent& e) { Radio(item.id,U(e.type));return true; };
    std::printf("%u ",n);
    ui::ConstructionInput input(panel,client);
    auto toggle=[&](bool pause) {
        if (n%5==0) {
            if (pause) panel.TogglePause(client);
            else panel.ToggleRepeat(client);
            return;
        }
        MauiEvent event;
        event.type=n%7 ? MET_JoystickButtonRelease : MET_JoystickButtonHeld;
        event.keyCode=n%3 ? 1 : 3;
        event.button=pause?EMJB_DPadDown:EMJB_DPadUp;
        using A=ui::ConstructionAction;
        auto action=plan.pad ? A::Button : (pause ? A::Pause : A::Repeat);
        std::printf(" h%u",U(input.Dispatch(action,controls[0],event)));
    };
    for (U pass=0;pass<3;++pass) {
        switch ((pass+n/5)%3) {
        case 0: toggle(false);break;
        case 1: toggle(true);break;
        case 2: panel.PauseAll(client,tree,(n>>3)&1);break;
        }
        for (auto& c:controls) Control(c.visible,c.checked);
        for (U i=0;i<=plan.count;++i) Control(units[i].mFlag220,units[i].mFlag221);
        std::printf("|");
    }
    std::puts("");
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
