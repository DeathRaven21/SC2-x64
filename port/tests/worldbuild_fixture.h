#pragma once
#include "worldorders_fixture.h"

namespace worldselect {
struct BuildPlan {
    Plan p;
    float limit,point[3];
    U layers,flags;
    bool enable,water,overrideWater,allowWater,waterChecks,deposit,mass,underway;
    bool pending,blockLand,blockWater;
    explicit BuildPlan(U i) : p(i) {
        U test=i%24;
        point[0]=test==0?3.f:test==1?253.f:22.f+float((i/3)%5)*.25f;
        point[1]=2;point[2]=18.5f;
        limit=test==2?0.f:test==3?-1.f:5.f;
        enable=(i/24)%6!=1;
        water=test>=4 && test<=9;
        overrideWater=test==4 || test==5;
        allowWater=test==4 || test==6;
        waterChecks=test==8 || test==9 || test==4;
        layers=test>=7 && test<=9?8u:1u;
        deposit=test==10 || test==11 || test==12;
        mass=test==11 || test==13;
        underway=test==16;
        pending=test==17 || test==18;
        blockLand=test==8 || test==11 || test==21;
        blockWater=test==7 || test==9;
        flags=test>=14 && test<=16?8u:0;
        for (U j=0;j<3;++j) {
            auto& unit=p.units[j];
            unit.queued=true;unit.dead=unit.factory=false;
            unit.category=j==0?1:j==1?3:test==15 || test==16?1:2;
            unit.selected=j==0?test!=23:j==1 && (i/24)%4==3;
            unit.position[0]=22;unit.position[1]=2;unit.position[2]=18;
            unit.count=j==0 && (i/24)%4!=2;
            unit.orders[0]=2;
            if (j==0 && (test==2 || test==3 || test==19)) unit.position[0]+=12;
            if (j==0 && test==20) unit.position[0]+=5;
            if (j==1 && (i/24)%5==2) unit.position[2]-=6;
            if (j==2 && (i/24)%3==1) unit.position[0]+=2;
        }
        p.types[2]=pending?10:2;
        std::memcpy(p.target[2],point,sizeof(point));
        if (test==18) p.target[2][0]+=2;
    }
};
template<class Driver,class Rules> void DispatchBuild(Rules rules,U n) {
    Data grids;
    std::vector<unsigned char> water(area,1);
    std::vector<std::uint16_t> heights((side+1)*(side+1),256);
    for (U i=0;i<n;++i) {
        BuildPlan plan(i);
        grids.costs[18*side+22]=plan.blockLand?255:1;
        water[18*side+22]=plan.blockWater?255:1;
        Driver driver(grids,rules);
        driver.Apply(plan.p);
        Show(i);
        driver.Build(plan,heights.data(),water.data());
        std::putchar('\n');
    }
}
} // namespace worldselect
