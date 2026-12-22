#pragma once
#include "freshproduction_fixture.h"

namespace terrainlua {
using namespace freshproduction;
struct Trial : Plan {
    std::string probe;
    void Describe(const unsigned char* cells) const {
        std::uint64_t digest=14695981039346656037ull;
        for (U i=0;i<map.w*map.h;++i) digest=(digest^cells[i])*1099511628211ull;
        Show(U(digest));
        Show(U(digest>>32));
    }
    explicit Trial(U i):Plan(i,false,nullptr) {
        map.hasWater=bool(i&1);
        map.elevation=3.75f+i%12*.125f;
        if (map.hasWater) map.BuildPayload(31,0,true);
        for (U z=0;z<=map.h;++z)
            for (U x=0;x<=map.w;++x)
                map.heights[z*(map.w+1)+x]=std::uint16_t((x*211+z*71+i*23)%1231);
        static const char* offset[]={"1.125","-3.25","'2.625'","nil","false","0"};
        probe="local n="+std::to_string(i)+" local offset="+offset[i%6]+R"(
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
assert(select('#',SetTerrainType(7,5,grass))==0)
assert(GetTerrainType(7,5)==grass)
SetTerrainType(7.9,'5.9',plain)
assert(GetTerrainType(7,5)==plain)
local function rect(a,b,c,d,t)
    assert(select('#',SetTerrainTypeRect({x0=a,y0=b,x1=c,y1=d},t))==0)
end
rect(-7,1.75,6.125,4.75,{TypeCode=-257.875})
rect(w-3,h-4,w+7,h+3,{TypeCode='514.5'})
rect(5,4,3,2,plain)
rect(0,0,0,1,plain)
rect(2,4,5,4,plain)
local a=math.mod(17*n,43)-4
local b=math.mod(13*n,41)-5
rect(a,b,a+math.mod(n,15),b+math.mod(3*n,19),{TypeCode=n})
SetTerrainType(-1,0,plain)
SetTerrainType(w,0,plain)
SetTerrainType(0,h,plain)
SetTerrainType(0,-1,plain)
SetTerrainType(4294967296,-.9,{TypeCode=128})
SetTerrainType(w-1,h-1,{TypeCode=n+256})
SetTerrainType(2,2,setmetatable({},{__index={TypeCode=99}}))
SetTerrainType(3,2,{TypeCode=false})
SetTerrainType(4,2,{TypeCode=-1793.5})
)";
    }
};
} // namespace terrainlua
