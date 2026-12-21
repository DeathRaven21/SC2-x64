#pragma once
#include "worldorders_fixture.h"

namespace worldselect {
constexpr const char* waypointScript=R"lua(
result=""
params={ ui_CurveSegments=38.75, ui_CurveSmoothness=21.375,
    ui_PathSmoothness=7.5, ui_MaxTextLOD=19, ui_CommandGraphMaxNodeUnits=-12.75,
    ui_MinWaypointSize=4.5, ui_MaxWaypointSize=15, ui_WaypointLineScale=1.5 }
function import(name)
    if name=='/lua/ui/game/commandwaypoint.lua' then
        return {CommandWaypointParams=params}
    end
    assert(name=='/lua/ui/game/commandgraph.lua')
    return {OnCommandGraphShow=function(on)
        result=result..type(on)..'='..tostring(on)..','
    end}
end
)lua";
constexpr const char* updateScript="params={ui_CommandClickScale=3.25}";
constexpr const char* clearScript="params=nil";

struct HitPlan {
    U n;
    Plan plan;
    float matrix[16]{.0625f,0,0,0,0,0,0,0,0,-.0625f,0,0,-1,1,0,1};
    float pixel[4]{},viewport[4]{12,7,128,128};
    float clip[2][4]{{1,0,0,8},{0,-1,0,-3}};
    U clips;
    bool overlap,selected,ferry;
    explicit HitPlan(U i) : n(i),plan(i),clips((i/5)%3),overlap(i%3==0),
        selected(i%2==1),ferry((i/3)%2==0) {
        for (U j=0;j<3;++j) {
            plan.units[j].queued=plan.units[j].factory=false;
            plan.units[j].selected=j==0;
            plan.units[j].dead=false;
        }
        for (auto& t:plan.types) t=ferry?19:2;
        pixel[0]=(i%4)*.015625f;
        pixel[1]=((i/4)%4)*.03125f;
        pixel[2]=((i/8)%5)*.0078125f;
        pixel[3]=i%7==0?.125f:.5f;
        viewport[0]+=float(i%9);
        viewport[1]+=float(i%5);
    }
    float Size(U j) const {
        return overlap?48.f:(n+j)%3==0?0.f:(n+j)%3==1?6.25f:200.f;
    }
    void Data(U j,float* out) const {
        float weight=float(1+((n+j)%3));
        float x=overlap && j<2 ? 4.f+float(j):4.f+float(j)*8;
        out[0]=x*weight;out[1]=float(1+((n+j)%5))*weight;out[2]=12*weight;out[3]=weight;
    }
    template<class F> void Query(F pick) const {
        for (U j=0;j<4;++j) {
            float x=viewport[0]+16.f+32.f*j;
            float y=viewport[1]+48.f;
            Show(pick(x,y));
            Show(pick(x+1,y));
            Show(pick(x-4.5f,y+.5f));
            Show(pick(x,y+float(n%18)));
            Show(pick(x+float(n%10)+.25f,y+float((n/5)%11)+.125f));
        }
    }
};

template<class Driver,class Rules> void HitCases(Rules rules,U n) {
    Data grid;
    for (U i=0;i<n;++i) {
        HitPlan p(i);
        Driver driver(grid,rules);
        driver.Apply(p.plan);
        Show(i);
        driver.Hit(p);
        std::putchar('\n');
    }
}
} // namespace worldselect
