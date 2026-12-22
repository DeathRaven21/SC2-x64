#include "worldview_native.h"
#include "../src/moho/ConstructionController.h"
#include "constructscroll_fixture.h"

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
    ui::Scene scene;
    ui::Element items[6];
    scene.visible=false;
    scene.active=true;
    for (U i=0;i<6;++i) {
        items[i].name=controls[i];
        items[i].checked=(n>>i)&1;
        if (Present(n,i)) scene.AddLayer(items[i]);
    }
    ui::ConstructionHost host;
    ui::ConstructionController panel(host);
    panel.scene=&scene;
    panel.offset=Offset(n);
    if (Selected(n)) panel.builders.try_emplace(&unit,&unit);
    ui::ConstructionController::Presentation view;
    view.strip=[&](UserUnit* p) { OnStrip(p?p->mId.value:0,panel.offset,unsigned(panel.tab)); };
    view.hotkeys=OnKeys;
    auto* bp=unit.mBlueprint->AsUnit();
    unit.mUnitVariable.mAttributes.mBlueprint=bp;
    SetCategory(driver.army.mCategories[1],rules,Supply(n));
    SetCategory(unit.mUnitVariable.mAttributes.mCategory,rules,0);
    SetCategory(bp->mEconomy.mBuildable,rules,65535);
    auto& client=driver.orders;
    std::printf("%u %u",n,panel.ChoiceCount(client));
    panel.NextStrip(client,view);
    panel.NextStrip(client,view);
    panel.PreviousStrip(client,view);
    panel.SelectTab(client,ui::ConstructionTab(n%7),view);
    panel.PreviousStrip(client,view);
    if (n&1) panel.ShowStrip(&unit,view);
    Report(panel.active,panel.offset,unsigned(panel.tab),
           items[3].style.textures[0].c_str(),items[4].style.textures[0].c_str(),
           items[5].style.textures[0].c_str());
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
