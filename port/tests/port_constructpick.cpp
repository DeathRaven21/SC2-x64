#include "worldview_native.h"
#include "../src/moho/ConstructionController.h"
#include "selectionbar_fixture.h"

namespace worldselect {
static void Case(Data& grid,RRuleGameRules* rules,U n) {
    SelectionCase plan(n);
    UserUnit units[25];
    Native driver(grid,rules);
    driver.view.army=plan.focus;
    ui::ConstructionHost host;
    host.controller=n%3!=1;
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
    if (n%7) client.cursorTarget.Set(units+plan.count);
    auto result=panel.RefreshBuilders(client);
    U first=unitId(panel.CurrentBuilder(client));
    U hover=unitId(panel.HoverBuilder(client));
    U current=driver.Mask(panel.builders),copy=driver.Mask(result);
    U single=panel.Available(client,true);
    U pointed=panel.Available(client,false);
    std::printf("%u %u %u %08x %08x %u %u ",n,hover,first,current,copy,single,pointed);
    client.cursorTarget.Set(nullptr);
    std::printf("%u %u %u\n",unitId(panel.CurrentBuilder(client)),driver.Mask(panel.builders),driver.Mask(result));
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
