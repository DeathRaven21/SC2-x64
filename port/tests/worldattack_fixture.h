#pragma once
#include "worldselect_fixture.h"

namespace worldselect {
constexpr const char* fighters=R"lua(
RegisterUnitBlueprint{BlueprintId='gunship',Categories={'OVERLAYANTIAIR'}}
RegisterUnitBlueprint{BlueprintId='tank',Categories={'OVERLAYDIRECTFIRE'}}
RegisterUnitBlueprint{BlueprintId='ship',Categories={'OVERLAYANTINAVY'}}
RegisterUnitBlueprint{BlueprintId='turret',Categories={'STRUCTURE'}}
RegisterUnitBlueprint{BlueprintId='other',Categories={}}
RegisterUnitBlueprint{BlueprintId='victim',Categories={}}
)lua";
struct AttackPlan {
    U owner,movement,layer,flags,targetLayer,weaponLayer,pathType,filter;
    bool enabled,secondary,overlay,structure;
    float min,max;
    explicit AttackPlan(U i) {
        constexpr U modes[]{0,6,9,3,0,10,2};
        constexpr U paths[]{6,5,1,6,6,1,5};
        owner=i%5;
        movement=modes[(i/5)%7];
        layer=(i/7)%2+1;
        flags=(i%19==3)?2:0;
        targetLayer=1u<<((i/11)%5);
        weaponLayer=(i/13)%4?31:8;
        pathType=paths[(i/17)%7];
        filter=(i/23)%6;
        structure=(i/37)%4==1;
        enabled=i%4!=0;
        secondary=i%11==4;
        overlay=(i/31)%2==1;
        min=(i%13==0)?10:2;
        max=(i%13==1)?10:(i%13==4)?8:18;
    }
};
template<class Driver,class Rules> void Attacks(Rules rules,U n) {
    Data grids;
    for (U i=0;i<n;++i) {
        grids.Apply(i);
        grids.costs[userretarget::cell]=i%7==6?254:i%7==5?253:1;
        Driver driver(grids,rules);
        Show(i);driver.Test(AttackPlan(i));
        std::putchar('\n');
    }
}
} // namespace worldselect
