#include "worldview_native.h"
#include "../src/moho/ConstructionInput.h"
#include "constructradial_fixture.h"

namespace worldselect {
static void SetCategory(EntityCategory& cat,RRuleGameRules* rules,U mask) {
    cat=EntityCategory{};
    cat.mHelper.mRules=rules;
    for (U i=0;i<16;++i) if ((mask>>i)&1) cat.mSet.Add(i);
}
static void Case(Data& grid,RRuleGameRules* rules,U n) {
    Native driver(grid,rules);
    driver.Apply(Tray(n));
    auto& unit=driver.units[0];
    Begin(n);
    ui::Scene scene;
    ui::Element controls[Count];
    scene.visible=false;
    scene.active=true;
    for (U i=0;i<Count;++i) {
        auto& c=controls[i];
        c.name=labels[i];
        c.visible=(n+i)%2;
        c.enabled=n%2;
        c.buttonState=(n+i)%3;
        if (Attached(n,i)) scene.AddLayer(c);
    }
    for (U i=0;i<3;++i) {
        controls[Indicators].children.push_back(controls+Marker+i);
        controls[Buttons].children.push_back(controls+Button+i);
        controls[Marker+i].children.push_back(controls+Child+i);
    }
    ui::ConstructionHost host;
    ui::ConstructionController panel(host);
    ui::ConstructionController::RadialView view;
    view.updates.queue=Queue;
    view.updates.builderStrip=Tooltip;
    view.refresh=[](ui::Element&) { ++refresh; };
    panel.scene=&scene;
    panel.iconDirectory="wheel";
    driver.view.army=OtherArmy(n)?~0u:0u;
    auto* bp=unit.mBlueprint->AsUnit();
    unit.mUnitVariable.mAttributes.mBlueprint=bp;
    SetCategory(driver.army.mCategories[1],rules,Allowed(n));
    SetCategory(unit.mUnitVariable.mAttributes.mCategory,rules,0);
    SetCategory(bp->mEconomy.mBuildable,rules,65535);
    for (U i=0;i<16;++i) {
        auto* record=dynamic_cast<RUnitBlueprint*>(rules->AtOrdinal(i));
        record->mGeneral.mBuildIconIndex=Icon(n,i);
        record->mGeneral.mBuildIconPage=Page(n,i);
    }
    if (n%4) for (U i=0;i<2;++i) {
        auto& items=unit.mUnitVariable.mUpgrades;
        UnitUpgrade item{bool((n>>2)&1),i && n%5 ? "MoDuLe" : "other"};
        items.InsertRange(items.end(),&item,&item+1);
    }
    auto report=[&](bool filled) {
        Report(filled,panel.active,panel.page,panel.selected.Get()==&unit);
        for (U i=0;i<8;++i) {
            auto* choice=panel.radialItems[i];
            Choice(choice?choice->mBlueprintOrdinal+1:0,controls[i].style.textures[0].c_str());
        }
        for (U i=Name;i<Info;++i) Caption(controls[i].style.text.c_str());
        for (U i=Info;i<Count;++i) {
            auto& c=controls[i];
            Flag(c.visible,c.enabled,c.buttonState);
        }
        End();
    };
    report(panel.ShowRadial(driver.orders,n%23==7?nullptr:&unit,Initial(n),view));
    if (n%9!=1) {
        panel.CycleRadial(driver.orders,n%2,&unit,view);
        report(false);
        if (n%2) {
            panel.builders.try_emplace(&unit,&unit);
            ui::ConstructionInput input(panel,driver.orders);
            input.radial=view;
            MauiEvent event;
            event.type=MET_JoystickButtonRelease;
            event.button=EMJB_Y;
            if (!input.Dispatch(ui::ConstructionAction::Button,controls[0],event)) std::abort();
        } else panel.CycleRadial(driver.orders,true,&unit,view);
        report(false);
    }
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
