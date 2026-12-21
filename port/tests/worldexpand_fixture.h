#pragma once
#include "worldclick_fixture.h"

namespace worldselect {
constexpr auto expandName="UI_ExpandCurrentSelection";
template<class Driver,class Rules> void ExpandTests(Rules rules,U n) {
    Data grids;
    for (U i=0;i<n;++i) {
        Show(i);
        ClickPlan p(i);
        if (i%23==0) for (auto& u:p.units) u.category=2;
        if (i%37==0) for (auto& u:p.units) u.category=0;
        grids.Apply(i);
        Driver d(grids,rules);
        d.Apply(p);
        d.Begin(p);
        d.Configure(i);
        d.Target(i%4);
        d.Expand(false,false,false);
        d.Expand(true,true,i%3==0);
        d.Expand(true,true,i%3!=0);
        d.Expand(true,false,false);
        d.ShowQueues();
        d.End();
        std::puts("");
    }
}
} // namespace worldselect
