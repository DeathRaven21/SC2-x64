#pragma once
#include "worldorders_fixture.h"

namespace worldselect {
constexpr const char* hoverScript=R"lua(
result=""
function import(name)
    if name=='/lua/ui/game/commandgraph.lua' then
        return {OnCommandGraphShow=function() end}
    end
    if name=='/lua/ui/game/commandmode.lua' then
        return { GetCommandMode=function() return mode,{name='factory'} end }
    end
    return {}
end
)lua";

struct HoverPlan {
    U n;
    Plan plan;
    bool pad,active,blocked,padFocus,targets,graph,padSnap,accept,buildTemplate;
    U mode,deposit,restriction,motion;
    float screen[2],point[3];
    explicit HoverPlan(U i) : n(i),plan(i),pad(i%3==1),active(i%11!=1),
        blocked(i%23==5),padFocus(i%17!=6),targets(i%6!=2),graph(i%7!=3),
        padSnap(i%13!=2),accept(i%4!=1),buildTemplate(i%5==4),mode((i/3)%4),
        deposit(1+(i/4)%2),restriction(1+(i/5)%3),motion((i/8)%3),
        screen{400.f+float(int(i%23)-11),300.f},point{13.5f,-.25f,15.f} {
        plan.units[1].category=1;
        if (i%7==1) point[0]+=.75f;
        if (i%7==2) point[0]+=9;
        if (i%7==3) point[0]+=250;
        if (i%7==4) point[0]+=1.5f;
        if (i%7==5) point[0]+=102.f;
        if (i%7==6) point[0]+=203.f;
        if (!pad && i%13==5) {
            U invalid=0x7fc00000;
            std::memcpy(point,&invalid,sizeof invalid);
        }
    }
    float Range() const { return n%3?float(10+n%170):100.f; }
    float MobileRange() const { return n%4?float(n%12)*.5f:2.f; }
    float AirRange() const { return n%5?float(n%21)*.25f:6.f; }
    float Tolerance() const { return n%3?float(n%40)*.25f:20.f; }
    float MinPixels() const { return n%3?float(n%18):20.f; }
    float MaxPixels() const { return n%3?float(n%64):90.f; }
    const char* CommandMode() const {
        if (mode==1) return "mode='build'";
        if (mode==2) return "mode='buildanchored'";
        return "mode=nil";
    }
    bool Hit(U phase) const { return (n+phase)%5!=1; }
    bool Near(U phase) const { return (n+phase)%6!=0; }
};

template<class Driver,class Rules> void HoverCases(Rules rules,U n) {
    Data grid;
    for (U i=0;i<n;++i) {
        HoverPlan p(i);
        Driver driver(grid,rules);
        driver.Apply(p.plan);
        Show(i);
        driver.Hover(p);
        std::putchar('\n');
    }
}
} // namespace worldselect
