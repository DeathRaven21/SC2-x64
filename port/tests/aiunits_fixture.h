#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace aiunits {
using U=std::uint32_t;
inline constexpr U count=15, army=2;
inline constexpr const char* ids[]{"TANK","radar","drone","Unit_Heavy","tower","Scout","upgrade","old"};
inline constexpr U index[]{0,1,0,2,3,5,4,5,2,1,3,4,0,4,5};
inline U Id(U j) { return ((j==0 ? army-1 : j+1==count ? army+1 : army)<<20)+j*23+3; }
inline U Flags(U i,U j) { return (i*(6263u+j*33u)+113u*j+j*j*9u)>>4; }
inline U Find(const std::string& key) {
    if (key=="alias/tank") return 0;
    for (U i=0;i<8;++i) if (!_stricmp(ids[i],key.c_str())) return i;
    return 8;
}
inline U Lookup(U ordinal) {
    if (ordinal==170) return 0;
    if (ordinal==269) return 7;
    return ordinal>=32 && ordinal<=38 ? ordinal-32 : 8;
}
inline int Ticks(U i) { return int((i*19088743u)^0xa21971e3u); }
inline float X(U i) { return float(i*2093u%6211u)*-.125f; }
inline float Y(U i) { return float(i*3781u%3211u)*.1875f; }
inline std::string Name(U j) { return "unit"+std::to_string(j); }

inline constexpr const char* init=R"lua(
brain={} other={}
setmetatable(brain,{__index=moho.aibrain_methods})
for i=0,14 do _G['unit'..i]={id=i} end
local insert=table.insert
local function tag(u) return u and u.id or -1 end
function sample(i)
    local category=({all,some,empty,same,extra})[i%5+1]
    local idle=({true,false,0,""})[(i%4)+1]
    local calls=0
    table.insert=function(t,x) calls=calls+1; insert(t,x) end
    local list
    if i%3==0 then list=brain:GetListOfUnits(category,idle)
    elseif i%3==1 then list=brain:GetListOfUnits(category,idle,false)
    else list=brain:GetListOfUnits(category,idle,true) end
    table.insert=insert
    assert(calls==#list)
    local entries={}
    for j,u in ipairs(list) do entries[j]=u.id end
    local first=brain:FindUnit(category,idle)
    local unrestricted=brain:FindUnit(category)
    local queries={false,{"missing","scout"},{"tower","unknown"},true,
       {"ALIAS\\tank","upgrade"},{"tank","radar"},{"SCOUT","drone"},{"Scout","tower"}}
    local arg=({"TaNk","SCout","absent","Unit_Heavy","Alias\\TANK","7"})[i%6+1]
    if i%7==0 then queries={} end
    local bp=brain:FindUpgradeBP(arg,queries)
    local u,target=brain:FindUnitToUpgrade(queries)
    local x,y=brain:GetArmyStartPos()
    result=table.concat({calls,table.concat(entries,","),tag(first),tag(unrestricted),
                        tostring(bp),tag(u),tostring(target),x,y,brain:GetNoRushTicks()}," ")
end
)lua";

template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])) : 1024;
    for (U i=0;i<n;++i) d.Step(i);
    return 0;
}
} // namespace aiunits
