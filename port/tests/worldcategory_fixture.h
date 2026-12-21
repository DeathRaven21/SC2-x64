#pragma once
#include "worldclick_fixture.h"
#include <string>

namespace worldselect {
constexpr auto categoryName="UI_SelectByCategory";
constexpr auto categoryUnits=R"lua(
RegisterUnitBlueprint{BlueprintId='one',Categories={'MOBILE','SELECTABLE','ENGINEER'}}
RegisterUnitBlueprint{BlueprintId='two',Categories={'MOBILE','SELECTABLE','COMMAND'}}
RegisterUnitBlueprint{BlueprintId='barrier',Categories={'WALL','SELECTABLE','MOBILE'}}
RegisterUnitBlueprint{BlueprintId='hidden',Categories={'MOBILE'}}
)lua";

template<class Driver,class Rules> void CategoryTests(Rules rules,U n) {
    static const char* const switches[]{
        "+Add", "+inview", "+Nearest", "+idle", "+GOTO", "+excludeEngineers", "+selectengineerslast", "+REMOVE"
    };
    static const char* const expressions[]{
        "MOBILE","ENGINEER","COMMAND","MOBILE -ENGINEER","MOBILE SELECTABLE","COMMAND, WALL","WALL","MISSING"
    };
    Data grids;
    for (U i=0;i<n;++i) {
        Show(i);
        ClickPlan plan(i);
        for (U j=0;j<3;++j) {
            auto& unit=plan.units[j];
            unit.category=(i/5+j)%4;
            unit.count=(i+5*j)%8==2;
            unit.orders[0]=j;
        }
        grids.Apply(i);
        Driver d(grids,rules);
        d.Apply(plan);
        d.Begin(plan);
        d.Prepare(i);
        std::string command=categoryName;
        for (U j=0;j<8;++j) if ((i>>j)&1u) command+=" "+std::string(switches[j]);
        d.Select((command+" "+expressions[(i/256)%8]).c_str(),i%11!=7);
        d.Select("UI_SelectByCategory +idle MOBILE +inview +GOTO",true);
        for (U j=0;j<4;++j) d.Select("UI_SelectByCategory +idle +goto +nearest MOBILE",true);
        d.Select("UI_SelectByCategory +goto MOBILE",true);
        d.Select("UI_SelectByCategory +add +remove ENGINEER, COMMAND",false);
        d.Select("UI_SelectByCategory +nearest +inview SELECTABLE",false);
        d.ShowQueues();
        d.End();
        std::puts("");
    }
}
} // namespace worldselect
