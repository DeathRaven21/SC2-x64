#pragma once
#include "float_fixture.h"
#include <string>

namespace aiarea {
using U=std::uint32_t;
constexpr U count=28;
constexpr U armyIndex[]{2,67,33,130,159,2};
constexpr U armyCount=sizeof(armyIndex)/sizeof(*armyIndex);
constexpr U ordinal[]{32,33,130,191};
constexpr U allegiance[][3]{{130,159,159},{33,159,33},{67,33,67}};
struct Point { float x,y,z; };
struct Box { Point low,high; };
inline U Id(U j) { return (j%2 ? 0xf0000000u:0x01200000u)+j*7+4; }
inline U ArmySlot(U i,U j) { return (i%19) ? (i+j)%armyCount:0u; }
inline U Flags(U i,U j) {
    return i%19 ? (j*7811u+i*3571u+(i^j)*870899u)>>8 : 0;
}
inline Point Location(U i,U j) {
    if (!j) return {27,-800,24}; // On radius five.
    if (j==1) return {24,800,20};
    return {24.f+float(int(Flags(i,j)%23)-11),float(i+j),20.f+float(int(Flags(i,j)%17)-8)};
}
inline Box Bounds(Point p) { return {{p.x-1,p.y-1,p.z-1},{p.x+1,p.y+1,p.z+1}}; }
// Sloped lines, exact axis alignments, a degenerate point and a side grazing the cluster.
inline Point LineStart(U i) {
    return {i%3==1?24.f:3.f,0.f,i%2?2.f:52.f};
}
inline Point LineEnd(U i) {
    if (i%11==0) return LineStart(i);
    return {i%3==1?24.f:58.f,float(int(i%9)-4),i%7==0?52.f:34.f};
}
inline std::string Name(U j) { return "unit"+std::to_string(j); }
inline constexpr const char* init=R"lua(
brain={} other={}
setmetatable(brain,{__index=moho.aibrain_methods})
for n=0,27 do _G['unit'..n]={id=n} end
function sample(i)
    local cat=({all,odd,even,empty,all})[i%5+1]
    local pos={24,55,20}
    local r=({32,5,0,-2,9,1,'30',false})[i%8+1]
    local side=({'Ally','enemy','NEUTRAL','3',1,'Ally|Enemy'})[i%6+1]
    local function get(...)
        local calls=0
        local insert=table.insert
        table.insert=function(t,x) calls=calls+1;insert(t,x) end
        local list=brain:GetUnitsAroundPoint(...)
        table.insert=insert
        local count=brain:GetNumUnitsAroundPoint(...)
        assert(#list==calls and calls==count)
        local text={}
        for j,u in ipairs(list) do text[j]=u.id end
        return count..'/'..table.concat(text,',')
    end
    result=get(cat,pos,r)..' '..get(cat,pos,r,side)..' '..get(cat,pos,r,'Enemy',0)
end
)lua";

template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])) : 1024;
    for (U i=0;i<n;++i) d.Step(i);
    return 0;
}
} // namespace aiarea
