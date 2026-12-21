#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace aibuild {
using U=std::uint32_t;
inline constexpr U count=8;
inline constexpr const char* names[]{"reactor","gantry","heavy/tower","wall","factory","5","cloaker","radar"};
inline constexpr U ordinals[]{32,33,34,35,36,101,189,233};
inline U Id(U j) { return (2u<<20)+j*31+1; }
inline U Flags(U i,U j) {
    // Four wide-open factory cases followed by scattered state combinations.
    if (i%16==0) return 3;
    if (i%16==1) return 3|(j%4)<<6;
    if (i%16==2) return 3|(j%4)<<8;
    if (i%16==3) return 3|(j%4)<<10;
    return (i*281729u+j*7289u+(i^j)*761173u)>>4;
}
inline U State(U i,U j) { return ((i+j)%4)<<5; }
inline U Target(U i,U j) { return (i*7+3*j)%(count+2); }
inline U Mask(U i,U k) {
    U seed=i*9583u+31u*k+(i^k)*78121u;
    return i%8==0 ? (k==2?0:255) : (seed>>k)&255u;
}
inline float X(U j) { return 3.f*float(j); }
inline float Z(U j) { return 4.f*float(j); }
inline std::string Name(U j) { return "unit"+std::to_string(j); }
inline constexpr const char* init=R"lua(
brain={} other={} dead={}
setmetatable(brain,{__index=moho.aibrain_methods})
for i=0,7 do _G['unit'..i]={id=i} end
function sample(i)
    local target=({odd,even,all,none})[(i%4)+1]
    local source=({all,odd,even,none})[(math.floor(i/4)%4)+1]
    local kind=({"power","DEFENSE","number","absent","RADAR"})[i%5+1]
    local list={{"defense","Heavy\\Tower","WALL"},{"number",5},{"Power","notFound","REACTOR","factory"},
                {"defense","gantry","reactor"},{"power","wall"},{"radar","cloaker","radar"}}
    local selected=brain:DecideWhatToBuild(unit0,kind,list)
    local n=brain:NumCurrentlyBuilding(target,source)
    local active=brain:IsAnyEngineerBuilding(target)
    local all=brain:GetAvailableFactories()
    local subset=brain:GetAvailableFactories({0,403,0},({-1,0,5,10,25,30,35,5.001})[i%8+1])
    local function describe(t)
        local ids={}
        for j,u in ipairs(t) do ids[j]=u.id end
        return table.concat(ids,",")
    end
    result=table.concat({tostring(selected),type(selected),n,tostring(active),describe(all),describe(subset)}," ")
end
)lua";
inline constexpr const char* failures[]{
    "local ok,s=pcall(requireUnit,{}); assert(not ok and string.find(s,'Expected a game object.',1,true))",
    "local ok,s=pcall(requireUnit,brain); assert(not ok and string.find(s,'Incorrect type of game object.',1,true))",
    "local ok,s=pcall(requireUnit,dead); assert(not ok and string.find(s,'Game object has been destroyed',1,true))"
};

template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])) : 1024;
    for (U i=0;i<n;++i) d.Step(i);
    return 0;
}
} // namespace aibuild
