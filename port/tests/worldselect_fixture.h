#pragma once
#include "userretarget_fixture.h"

namespace worldselect {
using userorders::Show;
using userorders::U;
using userorders::Wire;
using userretarget::side;
using userretarget::area;
using userretarget::Data;
constexpr const char* records=R"lua(
RegisterUnitBlueprint{BlueprintId='lifter',Categories={'MOBILE','TRANSPORTATION','AIR'}}
RegisterUnitBlueprint{BlueprintId='ground',Categories={'MOBILE','LAND'}}
RegisterUnitBlueprint{BlueprintId='factory',Categories={'RALLYPOINT'}}
RegisterUnitBlueprint{BlueprintId='engineer',Categories={'MOBILE','LAND','REBUILDER'}}
RegisterUnitBlueprint{BlueprintId='teleporter',Categories={'MOBILE','AIR','TELEPORTATION'}}
RegisterUnitBlueprint{BlueprintId='carrier',Categories={'TRANSPORTATION','AIR','AIRSTAGINGPLATFORM'}}
RegisterUnitBlueprint{BlueprintId='mobilefac',Categories={'MOBILE','LAND','RALLYPOINT'}}
RegisterUnitBlueprint{BlueprintId='plain',Categories={}}
)lua";
inline void Point(const float* pos) {
    U bits[3]{};
    std::memcpy(bits,pos,sizeof(bits));
    for (auto b:bits) Show(b);
}
struct Plan {
    struct Unit {
        U category,move,path,fire;
        bool dead,queued,factory,selected;
        float position[3];
        U orders[4]{},count=0;
    } units[3]{};
    U types[4]{};
    float target[4][3]{},cursor[3]{22.5f,4,18.5f};
    explicit Plan(U i) {
        constexpr U last[]{2,4,18,20,19,5,9,12,13,4};
        U common=i%2?2:4;
        types[0]=types[1]=common;
        types[2]=i%3?common:last[(i/19)%10];
        types[3]=last[(i/5)%10];
        for (U c=0;c<4;++c) {
            if ((i+c)%23==0) continue; // origin is also a real destination
            target[c][0]=32.5f+c;
            target[c][1]=-3.25f;
            target[c][2]=48.75f+c;
        }
        for (U j=0;j<3;++j) {
            U k=i+j*13;
            auto& u=units[j];
            u.category=(i/5+j*3)%8;
            u.move=u.category==2?0:k%11;
            u.path=k%5==0?7:k%5==2?5:1;
            u.fire=(k/4)%3;
            u.dead=k%17==9;
            u.queued=k%13!=8;
            u.factory=u.category==2 || k%7==3;
            u.selected=i%31!=0 && (i%4==0 || j<=i%3);
            u.position[0]=12.5f+j;u.position[1]=-1.25f+j;u.position[2]=14.f+j;
            if (k%16==4) continue;
            if (k%2) u.orders[u.count++]=0;
            if (k%7!=1) u.orders[u.count++]=1;
            if (k%5!=1) u.orders[u.count++]=2;
            if (k%4==3) u.orders[u.count++]=3;
        }
    }
};
template<class Driver,class Rules> void Run(Rules rules,U n) {
    Data grids;
    for (U i=0;i<n;++i) {
        Plan p(i);
        grids.Apply(i);
        Driver driver(grids,rules);
        Show(i);
        driver.Apply(p);
        driver.Query();
        std::putchar('\n');
    }
}
} // namespace worldselect
