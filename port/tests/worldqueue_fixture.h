#pragma once
#include "worldorders_fixture.h"

namespace worldselect {
constexpr const char* queueScript=R"lua(
result=""
params={ui_CommandGraphMaxNodeUnits=1}
function import(name)
    if name=='/lua/ui/game/commandgraphparams.lua' then
        return {CommandGraphParams={default={orderline_texture='shared.dds'}}}
    end
    if name=='/lua/ui/game/commandgraph.lua' then
        return { OnCommandGraphShow=function(on) result=result..(on and 'Y' or 'N') end }
    end
    assert(name=='/lua/ui/game/commandwaypoint.lua')
    return { CommandWaypointParams=params, CalculateWaypointLineWidth=function(n)
        result=result..'W'..n
        return n*2.75+.125
    end }
end
)lua";
constexpr const char* queueRecords=R"lua(
RegisterUnitBlueprint{BlueprintId='mobile',Categories={'MOBILE','LAND'}}
RegisterUnitBlueprint{BlueprintId='ignore',Categories={'INSIGNIFICANTUNIT'}}
RegisterUnitBlueprint{BlueprintId='factory',Categories={'FACTORY','STRUCTURE'}}
RegisterUnitBlueprint{BlueprintId='plain',Categories={}}
RegisterUnitBlueprint{BlueprintId='mobilefac',Categories={'FACTORY','MOBILE'}}
)lua";

struct QueuePlan {
    Plan plan;
    U n,target,hover;
    bool skip[3];
    explicit QueuePlan(U i) : plan(i),n(i),target(i%5),hover(i%6+42) {
        auto& p=plan;
        const U loops[]{12,13,17,18,19,20,36,2,25,38};
        p.types[0]=i%46;
        p.types[1]=loops[i/3%10];
        p.types[2]=i/7%46;
        p.types[3]=i%5==0?10:2;
        for (U j=0;j<3;++j) {
            U k=i+j*7;
            auto& unit=p.units[j];
            unit.category=(i/13+j)%5;
            unit.queued=k%9!=1;
            unit.factory=k%4!=0;
            unit.count=0;
            skip[j]=k%11==7;
            if (k%19==3) continue;
            if (k%3!=1) unit.orders[unit.count++]=0;
            unit.orders[unit.count++]=1;
            if (k%10!=5) unit.orders[unit.count++]=2;
            if (k%4!=0) unit.orders[unit.count++]=3;
        }
    }
    bool EntityTarget() const { return n%4==0; }
    int Limit() const { return 1+int(n%4); }
    bool Air(U j) const { return (n+j)%3==2; }
    float Speed(U j) const { return (int((n+j*5)%17)-2)*.625f; }
    float AirSpeed(U j) const { return (int((n+j*7)%19)-3)*.75f; }
    U Member(U j) const { return (n/3+j)%3; }
};

template<class Driver,class Rules> void QueueCases(Rules rules,U n) {
    Data grid;
    for (U i=0;i<n;++i) {
        QueuePlan p(i);
        Driver driver(grid,rules);
        driver.Apply(p.plan);
        Show(i);
        driver.Populate(p);
        std::putchar('\n');
    }
}
} // namespace worldselect
