#pragma once
#include "freshproduction_fixture.h"

namespace terrainlua {
using namespace freshproduction;
struct Trial : Plan {
    std::string probe;
    explicit Trial(U i):Plan(i,false,nullptr) {
        map.hasWater=bool(i&1);
        map.elevation=3.75f+i%12*.125f;
        if (map.hasWater) map.BuildPayload(31,0,true);
        for (U z=0;z<=map.h;++z)
            for (U x=0;x<=map.w;++x)
                map.heights[z*(map.w+1)+x]=std::uint16_t((x*211+z*71+i*23)%1231);
        static const char* offset[]={"1.125","-3.25","'2.625'","nil","false","0"};
        probe=std::string("local offset=")+offset[i%6]+R"(
local w,h=GetMapSize()
assert(w and h)
assert(select('#',GetWaterHeight())==1 and GetWaterHeight(1,2)==GetWaterHeight())
result=result..' water='..GetWaterHeight()
local grass=GetTerrainType(-3,0)
local plain=GetTerrainType(7,5)
assert(plain.TypeCode==0 and grass.TypeCode==1)
grass.HeightOffset=offset
plain.HeightOffset=-2.875
local function q(x,z)
    local t=GetTerrainType(x,z)
    local a=GetTerrainHeight(x,z)
    local b=GetSurfaceHeight(x,z)
    local c=GetTerrainTypeOffset(x,z)
    result=result..'/'..(t and t.TypeCode or '-')..','..a..','..b..','..c
end
result=result..':'..w..'x'..h
q(0,0) q(7,5) q(7.875,5.5) q('7.4','5.125')
q(8,5) q(2.375,11.25) q(-1,-3) q(-0.75,0)
grass.HeightOffset=4.875
plain.HeightOffset=nil
assert(grass==GetTerrainType(1,1) and plain==GetTerrainType(7.25,5.875))
q(7.25,5.875) q(1.75,3.625)
q(w-1.5,h-1.875) q(w,h) q(w+1,h+1) q(nil,false)
assert(select('#',FlattenMapRect('2.9',3.8,3.9,'4.25',7.8125))==0)
q(2,3) q(5,7) q(5.25,7.25) q(6,7)
FlattenMapRect(w-1,h-1,7,7,13.03)
q(w-1,h-1) q(w,h)
FlattenMapRect(3,3,-1,2,99)
q(3,3)
FlattenMapRect(4,4,0,0,'3.05')
q(4,4)
FlattenMapRect()
q(0,0)
)";
    }
};
} // namespace terrainlua
