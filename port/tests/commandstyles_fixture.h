#pragma once
#include "float_fixture.h"
#include <string>

namespace commandstyles {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline std::string Script(U i) {
    return "local i="+std::to_string(i)+R"lua(
local params={
    default={
        arrowhead_cap_offset=i*.125,
        orderline_color='ff334455',
        orderline_selected_color='DarkBlue',orderline_highlight_color='ffffaa00',
        orderline_glow=.75,orderline_selected_glow=-.25,orderline_highlight_glow=.333,
        waypoint_color='ff007733',waypoint_selected_color='Red',
        waypoint_highlight_color='ffffffff',waypoint_highlight_scale=3.25,
        orderline_texture='line'..i,waypoint_texture='node'..i,arrowhead_texture='arrow'..i
    },
    base={orderline_anim_rate=0.375,waypoint_scale=1.25,
          arrowhead_cap_offset=-2,orderline_texture='parent'},
    more={inherit_from='base',orderline_uv_aspect_ratio=-.125,waypoint_texture='inherited'},
    UNITCOMMAND_Move={inherit_from='more',orderline_anim_rate=i*.03125,
                      waypoint_scale=i/3,waypoint_color='AliceBlue'},
    UNITCOMMAND_Stop={waypoint_color='notacolor',orderline_texture='missing'},
    UNITCOMMAND_None={waypoint_texture='none',waypoint_selected_scale=14},
    UNITCOMMAND_Ability={inherit_from='UNITCOMMAND_Move',orderline_glow=5.75,
                         arrowhead_texture='ability',waypoint_highlight_color=12345},
    UNITCOMMAND_Attack={inherit_from='absent',waypoint_scale='2.5',orderline_color='00ff00'}
}
if i%3==0 then params.default.waypoint_texture=nil end
if i%5==0 then params.default.orderline_texture=nil end
if i%7==0 then params.default.arrowhead_texture=nil end
if i%11==0 then params.UNITCOMMAND_Move.inherit_from=nil end
if i%13==0 then params.default.orderline_anim_rate=i+.375 end
if i%17==0 then params=false end
function import(name)
    assert(name=='/lua/ui/game/commandgraphparams.lua',name)
    return {CommandGraphParams=params}
end
)lua";
}
inline U token;
inline U Load(const char* name,bool icon,U flag) {
    std::printf("%d [%s] %u\n",icon,name,flag);
    return std::strcmp(name,"missing")?++token:0;
}
inline void Record(U line,U node,U arrow,const U* values) {
    std::printf("%u %u %u ",line,node,arrow);
    for (U i=0;i<15;++i) std::printf("%08x",values[i]);
    std::puts("");
}
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):256;
    for (U i=0;i<n;++i) {
        token=0;
        Driver driver;
        driver.Read(Script(i));
        driver.Read(Script(i+7));
    }
    return 0;
}
} // namespace commandstyles
