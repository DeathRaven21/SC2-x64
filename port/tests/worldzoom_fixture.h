#pragma once
#include "worldcategory_fixture.h"

namespace worldselect {
constexpr auto zoomUnits="a,b,c={tag='a'},{tag='b'},{tag='c'}";
template<class Driver,class Rules> void ZoomTests(Rules rules,U n) {
    Data grids;
    for (U i=0;i<n;++i) {
        Show(i);
        ClickPlan plan(i);
        for (U j=0;j<3;++j) {
            auto& unit=plan.units[j];
            unit.category=(i/5+j)%4;
            unit.count=(i+5*j)%8==2;
            unit.orders[0]=j;
            unit.position[1]=float(int(i%37)-18)*.2f*(j+1);
        }
        grids.Apply(i);
        Driver d(grids,rules);
        d.Apply(plan);
        d.Begin(plan);
        d.Init(i);
        d.Run("UISelectionByCategory('MOBILE',false,false,false,false)",true);
        const char* expr=i%3==0?"ENGINEER, COMMAND":i%3==1?"MOBILE -ENGINEER":"MOBILE";
        std::string script="UISelectionByCategory('"+std::string(expr)+"'";
        for (U bit=0;bit<4;++bit) script+=((i>>bit)&1)?",true":",false";
        script+=')';
        d.Run(script.c_str(),i%7!=0);
        d.Run("UISelectionUnselectAll()",true);
        d.Run("UISelectAndZoomTo(a)",i%5!=0);
        d.Run("UISelectAndZoomTo(b,2.75)",true);
        d.Run("UISelectAndZoomTo(c,1.25,false)",true);
        d.Run("UIZoomTo({c,a})",i%7!=0);
        d.Run("UIZoomTo({b,c,a,b},0.375)",true);
        d.Run("UIZoomTo({a},4,true)",true);
        d.Run("UIZoomTo({})",true);
        d.Run("UISelectionUnselectAll()",true);
        d.Finish();
        std::puts("");
    }
}
} // namespace worldselect
