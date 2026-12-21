#pragma once
#include "worldinput_fixture.h"

namespace worldselect {
constexpr const char* clickUnits=R"lua(
RegisterUnitBlueprint{BlueprintId='one',Categories={'MOBILE','SELECTABLE'}}
RegisterUnitBlueprint{BlueprintId='two',Categories={'MOBILE','SELECTABLE'}}
RegisterUnitBlueprint{BlueprintId='barrier',Categories={'WALL','SELECTABLE'}}
RegisterUnitBlueprint{BlueprintId='hidden',Categories={'MOBILE'}}
)lua";

struct ClickPlan : Plan {
    U n;
    explicit ClickPlan(U i) : Plan(i),n(i) {
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            u.category=j ? ((i+7*j)%11<8?0:1) : i%13==2 ? 2 : i%17==3 ? 3 : 0;
            u.queued=true;u.factory=false;u.count=0;
            u.dead=j && (i+j)%11==0;
            u.selected=(i>>(j+2))&1;
        }
    }
    bool Built(U j) const { return j && (n+j)%7==1; }
    U State(U j) const { return (n+j)%13==4?4:(n+j)%9==7?32:0; }
    U Army(U j) const { return (n+3*j)%13==0 ? 1 : (n+3*j)%17==5 ? 255 : 0; }
    U Id(U j) const { return (Army(j)<<20)+12+j; }
    bool Visible(U j) const { return (n+j)%4!=1; }
    bool Indexed(U j) const { return (n+j)%7!=2; }
    U Focus() const { return n%23==0 ? ~0u:0u; }
    U Client() const { return n%17==8 ? 255u : 0; }
    bool Debug() const { return n%5==2; }
    bool Alt() const { return n%3==1; }
    bool Anything() const { return n%7>=2; }
    bool Defeated(U j) const { return (n+j)%3==1; }
    bool AllowChange() const { return n%9==8; }
    bool AllowDefeated() const { return n%5>1; }
    bool Controls(U j) const { return j==0 ? (n%5!=0) : n%7==4; }
};

template<class Driver,class Rules> void ClickTests(Rules rules,U n) {
    Data grids;
    for (U i=0;i<n;++i) {
        Show(i);
        ClickPlan p(i);
        grids.Apply(i);
        Driver d(grids,rules);
        d.Apply(p);
        d.Begin(p);
        for (int k:{-1,0,1}) d.Request(k);
        for (U k=0;k<4;++k) {
            U hit=(i+k)%4;
            d.Target(hit);
            d.Act(false,(i/3+5*k)%8);
            d.Act(true,((i/5+k)&3)|(((i+k)&1)?512:0));
        }
        d.Target(0);
        for (U keys:{0u,1u,2u,3u,3u,4u}) d.Act(false,keys);
        for (U keys:{0u,1u,512u,513u}) d.Act(true,keys);
        d.DriverProbe(i);
        d.ShowQueues();
        d.End();
        std::puts("");
    }
}
} // namespace worldselect
