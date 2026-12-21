#pragma once
#include "worldselect_fixture.h"

namespace worldselect {
constexpr const char* strategicUnits=R"lua(
RegisterUnitBlueprint{BlueprintId='ground',Categories={'MOBILE','LAND','SELECTABLE'}}
RegisterUnitBlueprint{BlueprintId='engineer',Categories={'MOBILE','ENGINEER'}}
RegisterUnitBlueprint{BlueprintId='module',Categories={'UPGRADEMODULE'}}
RegisterUnitBlueprint{BlueprintId='factory',Categories={'STRUCTURE'}}
)lua";
inline void CheckClump(bool ok) { if (!ok) std::abort(); }
inline const char* Personality(U i) {
    return i%9==8?"Human X":i%7==6?"Normal":"Human";
}
inline U Category(U i,U j) { return j==2 && i%3?1+i%3:!j && i%13==12?1:0; }
struct Placement { int x,y;bool visible;int hover; };
inline Placement Place(U i,U j) {
    constexpr int xy[][2]={{0,0},{50,1},{50,6},{51,1},{800,600},{801,600},{-1,0},
                           {799,-1},{800,601},{799,600},{60,80},{62,79},{61,79}};
    U k=(i+j)%13;
    return {xy[k][0],xy[k][1],(i+2*j)%3!=0,int((i+j)%3)};
}
inline unsigned Trigger(U i) {
    constexpr U levels[]{0,199,200,201,255};
    return levels[i%5];
}
inline const char* issued[]{
    "UIIssuedCommand{Units={}}","UIIssuedCommand{Units={a}}",
    "UIIssuedCommand{Units={b}}","UIIssuedCommand{Units={b,a}}",
    "UIIssuedCommand{Units={c}}","UIIssuedCommand{Units={a,c}}",
    "UIIssuedCommand{Units={b,c}}","UIIssuedCommand{Units={a,b,c,a}}",
};
template<class Driver,class Rules> void CheckStrategy(Rules rules,U n) {
    Data data;
    for (U i=0;i<n;++i) {
        Show(i);
        Driver d(data,rules);
        d.Init(i);
        d.Enable(i);
        d.Summary();
        if (i%3) {
            d.Created(0);d.Created(1);d.Created(2);
            d.Summary();
        }
        for (U mask:{(i>>4)&7,3u,3u,5u,2u,7u,0u}) {
            d.Issue(mask);
            d.Summary();
            if (mask==2) d.Pick(i^1u);
        }
        d.Pick(i);
        if (i%5==3) {
            d.Expire((i/5)%2);
            d.Pick(i);
        }
        d.Remove(i%3);
        d.Summary();
        d.End();
        std::putchar('\n');
    }
}
} // namespace worldselect
