#pragma once
#include "worldorders_fixture.h"

namespace worldselect {
constexpr const char* timingRecords=R"lua(
RegisterUnitBlueprint{BlueprintId='constructor',Categories={'ENGINEER','MOBILE'}}
RegisterUnitBlueprint{BlueprintId='factory',Categories={'FACTORY','STRUCTURE'}}
RegisterUnitBlueprint{BlueprintId='tank',Categories={'MOBILE'}}
RegisterUnitBlueprint{BlueprintId='mobilefactory',Categories={'ENGINEER','FACTORY'}}
)lua";
constexpr const char* timingScript=R"lua(
result=""
u0={id="A",mult=1}
u1={id="B",mult=2.25}
u2={id="C",mult=3.75}
__blueprints={}
for i=0,7 do __blueprints[i]={Economy={idx=i,cost=5.125+i*3.375}} end
function import(path)
    if path~='/lua/sim/game.lua' then error(path) end
    result=result..'I'
    return { GetConstructEconomyModel=function(u,e)
        result=result..u.id..e.idx
        if mode==1 then return 0 end
        if mode==2 and u==u0 then return -1 end
        if mode==3 then return '7.25' end
        if mode==4 and u==u1 then return nil end
        if mode==5 and u==u2 then return {} end
        if mode==6 then return 1e23 end
        if mode==7 then return 0.01 end
        if mode==8 and u==u1 then error('skip builder') end
        return e.cost/u.mult,100,2
    end }
end
)lua";
struct TimePlan {
    Plan plan;
    U n,tick;
    explicit TimePlan(U i) : plan(i),n(i) {
        tick=i%31==2 ? 0:i%31==3 ? 1:i%31==4 ? ~5u:40+i*7;
        auto& p=plan;
        p.types[0]=i%3==1?9:10;
        p.types[1]=i%46;
        p.types[2]=2;
        p.types[3]=i%7==4?4:9;
        for (U j=0;j<3;++j) {
            auto& unit=p.units[j];
            unit.category=(i/3+j)%4;
            unit.queued=true;
            unit.factory=false;
            unit.count=2;
            unit.orders[0]=((i+2*j)%7)/2;
            unit.orders[1]=(unit.orders[0]+1)%4;
        }
    }
    U Project(U j) const { return (n+3*j)%5==0 ? ~0u:12+((n+2*j)/3)%3; }
    float Health(U j) const { return (int((n+5*j)%17)-3)*10.125f; }
    float MaxHealth(U j) const { return (n+7*j)%9==8?0.f:100.f; }
    float Speed(U j) const { return (n%5+j)*1.375f; }
    U Mode() const { return n/11%8; }
    bool Member(U i,U j) const { return ((n/7+i*3+j)%5)<3; }
    bool Blueprint(U i) const { return (n+i*7)%11!=3; }
    U Cached(U j) const { return j==2 && n%4==1?tick+22:0; }
    template<class F> void Connections(F edge) const {
        edge(4,0);
        edge(0,1);
        edge(0,2);
        if (n%2) edge(1,2);
        edge(1,3);
        edge(2,3);
        if (n%5==1) edge(5,3); // absent source
        if (tick>1 && n%3==2) edge(3,0); // patrol loop
    }
};
template<class Driver,class Rules,class UI> void TimeCases(Rules rules,U n,UI& ui) {
    Data grid;
    for (U i=0;i<n;++i) {
        TimePlan p(i);
        Driver driver(grid,rules);
        driver.Apply(p.plan);
        Show(i);
        driver.Compare(p,ui);
        std::putchar('\n');
    }
}
} // namespace worldselect
