#pragma once
#include "worldqueue_fixture.h"

namespace worldselect {
constexpr const char* updateGraphScript=R"lua(
result=""
function import(name)
    if name=='/lua/ui/game/commandgraphparams.lua' then
        return {CommandGraphParams={default={orderline_anim_rate=1.5}}}
    elseif name=='/lua/ui/game/commandgraph.lua' then
        return {OnCommandGraphShow=function(on) result=result..(on and 'Y' or 'N') end}
    end
    assert(name=='/lua/ui/game/commandwaypoint.lua')
    return {CommandWaypointParams={ui_CommandGraphMaxNodeUnits=3},CalculateWaypointLineWidth=function(n)
        result=result..'W'..n
        return n*1.375
    end}
end
)lua";

struct UpdatePlan : QueuePlan {
    U tick;
    float point[3];
    explicit UpdatePlan(U i) : QueuePlan(i),tick(i%19?i*13+2:~0u-i),
        point{float(i%141)+.5f,float(i%27)-4.5f,float(i%31)+.125f} {
        const U ordinary[]{2,4,19,21,22,1,2,4};
        for (U j=0;j<4;++j) plan.types[j]=ordinary[(i+j*3)%8];
    }
    U Edited() const { return (n/5)%4; }
    U Drag() const { return (n/7)%4; }
};

template<class Driver,class Rules> void UpdateCases(Rules rules,U n) {
    Data grid;
    for (U i=0;i<n;++i) {
        UpdatePlan p(i);
        Driver driver(grid,rules);
        driver.Apply(p.plan);
        Show(i);
        driver.Populate(p);
        std::putchar('\n');
    }
}
} // namespace worldselect
