#pragma once
#include "commandlabel_fixture.h"
#include "worldqueue_fixture.h"

namespace worldselect {
constexpr const char* passScript=R"lua(
result=''
local style={
    orderline_texture='line',orderline_uv_aspect_ratio=1.5,orderline_anim_rate=.125,
    orderline_color='ff355799',orderline_selected_color='ffaabbcc',orderline_highlight_color='ff997733',
    orderline_glow=.75,orderline_selected_glow=.5,orderline_highlight_glow=.125,
    waypoint_texture='node',waypoint_scale=1.75,waypoint_highlight_scale=3,waypoint_selected_scale=4.25,
    waypoint_color='ff345678',waypoint_selected_color='ffabcdef',waypoint_highlight_color='ff774499'
}
function import(name)
    if name=='/lua/ui/game/commandgraphparams.lua' then
        return {CommandGraphParams={default=style}}
    elseif name=='/lua/ui/game/commandgraph.lua' then
        return {OnCommandGraphShow=function(on) result=result..(on and 'Y' or 'N') end}
    elseif name=='/lua/user/prefs.lua' then
        return {GetOption=function(key) result=result..key return enabled end}
    end
    assert(name=='/lua/ui/game/commandwaypoint.lua')
    return {CommandWaypointParams={ui_CommandGraphMaxNodeUnits=3,ui_CurveSegments=5,
        ui_WaypointLineScale=1.25,ui_CurveSmoothness=50,ui_MinWaypointSize=7,ui_MaxWaypointSize=100},
        CalculateWaypointLineWidth=function(n) return n*1.375 end}
end
)lua";
struct PassPlan : HitPlan {
    LabelPlan label;
    float view[16]{},projection[16]{};
    explicit PassPlan(U i) : HitPlan(i),label(i) {
        for (U j=0;j<3;++j) {
            auto& unit=plan.units[j];
            unit.category=0;
            unit.queued=j<=i%3 && i%11!=0;
            unit.count=1;
            unit.orders[0]=0;
        }
        // A hidden first command splits the origins while keeping one
        // visible waypoint. The two texture passes must visit every edge.
        if (i%5==1) {
            auto& unit=plan.units[1];
            plan.types[1]=1;
            unit.count=2;
            unit.orders[0]=1;
            unit.orders[1]=0;
        }
        for (U k=0;k<16;++k) {
            view[k]=(int(k*17+i%83)-69)*.0625f;
            projection[k]=(int(i%31)-int(k*9))*.125f;
        }
        viewport[0]+=.375f;
        viewport[1]-=.0625f;
        viewport[2]=431.75f+i%23;
        viewport[3]=370.25f+i%13;
    }
    const char* Options() const { return label.enabled?"enabled=true":"enabled=false"; }
};

template<class Driver,class Rules> void PassCases(Rules rules,U n) {
    Data grid;
    for (U i=0;i<n;++i) {
        PassPlan p(i);
        Driver driver(grid,rules);
        driver.Apply(p.plan);
        Show(i);
        driver.Draw(p);
        std::putchar('\n');
    }
}
template<class M> inline void MatrixBits(const M& m) {
    for (auto& row:m.row) for (auto value:row) Show(floats::Bits(value));
}
} // namespace worldselect
