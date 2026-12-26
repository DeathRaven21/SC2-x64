#pragma once
#include "worldbuild_fixture.h"

namespace worldselect {
constexpr const char* dragScript=R"lua(
result=""
function import(name)
    if name=='/lua/ui/game/commandmode.lua' then
        return {GetCommandMode=function() return nil end}
    end
    if name=='/lua/ui/game/commandgraphparams.lua' or
       name=='/lua/ui/game/commandwaypoint.lua' then return {} end
    assert(name=='/lua/ui/game/commandgraph.lua')
    return {
        OnCommandDragBegin=function(...) result=result..'B'..select('#',...) end,
        OnCommandDragEnd=function(e,id)
            result=result..'E'..e.Type..':'..e.MouseX..':'..e.MouseY..':'..e.KeyCode..':'..id
        end
    }
end
)lua";

struct EditPlan : BuildPlan {
    U id,n;
    bool tracked,entity,abort,pad;
    U motions;
    float end[3];
    explicit EditPlan(U i) : BuildPlan(i),id(i%23?44:404),n(i),
        tracked(i%5!=2),entity(i%4==2),abort(i%7==0),pad(i%3==0),motions((i/3)%3),
        end{float(int((i*7)%20)+9)+.25f,4,float(int(i%19)+9)+.75f} {
        p.types[2]=entity?4:i%4==1?2:10;
        p.units[0].count=0;
        if (i%9!=1) p.units[0].orders[p.units[0].count++]=0;
        p.units[0].orders[p.units[0].count++]=2;
        for (U n=0;n<3;++n) p.units[n].move=0;
        if (i%13==0) end[0]=-12.5f;
        if (i%19==0) end[2]=397;
    }
};

template<class Driver,class Rules> void EditCases(Rules rules,U count) {
    Data grids;
    std::vector<std::uint16_t> heights((side+1)*(side+1),256);
    heights[18*(side+1)+22]=258;
    for (U i=0;i<count;++i) {
        EditPlan p(i);
        Driver driver(grids,rules);
        driver.Apply(p.p);
        Show(i);
        driver.Edit(p,heights.data());
        std::putchar('\n');
    }
    // Edit one queued formation move and drag its target five units
    // along Z. Compare release with cancelling that same gesture.
    for (bool cancel:{false,true}) {
        EditPlan p(1);
        p.tracked=true;p.entity=false;p.pad=false;
        p.id=44;p.abort=cancel;p.motions=2;
        p.p.types[2]=4; // UNITCOMMAND_FormMove
        p.p.units[0].count=1;
        p.p.units[0].orders[0]=2;
        p.p.target[2][0]=p.end[0]=p.point[0];
        p.p.target[2][1]=p.end[1]=p.point[1];
        p.p.target[2][2]=p.point[2];
        p.end[2]=p.point[2]+5;
        Driver driver(grids,rules);
        driver.Apply(p.p);
        Text("drag");Show(cancel);
        driver.Edit(p,heights.data());
        std::putchar('\n');
    }
}
} // namespace worldselect
