#pragma once
#include "aibuild_fixture.h"

namespace production {
using aibuild::U;
using aibuild::names;
using aibuild::ordinals;
using aibuild::Name;
constexpr U producers=4,types=8;
inline constexpr const char* init=R"lua(
brain={} other={} dead={}
setmetatable(brain,{__index=moho.aibrain_methods})
for i=0,3 do _G['unit'..i]={id=i} end
function sample(i)
    local row={"Heavy\\Tower",1,2.75}
    local list={{"radar",0,1},"skip",row,{5,0,"3"},{"reactor",1,1},row}
    if i%13==2 then list[1]={"missing",0,4} end
    local ordered={unit3,dead,unit0,unit1,unit2,unit3}
    local function selected(t)
        if not t then return "-" end
        local value="+"
        for j,v in ipairs(t) do value=value..v.id end
        return value
    end
    local function inspect()
        return selected(brain:CanBuildPlatoon(list,ordered)).."/"..
            selected(brain:CanBuildPlatoon(list)).."/"..
            selected(brain:CanBuildPlatoon({row},{unit1,unit0}))
    end
    result=inspect()
    assert(not brain:CanBuildPlatoon(list,{}))
    assert(not brain:CanBuildPlatoon(list,{dead,dead}))
    assert(not brain:CanBuildPlatoon(false))
    assert(next(brain:CanBuildPlatoon({}))==nil)
    local scale=({1,2,.5,1.7,.33,0,-1,"2.3"})[i%8+1]
    local makers=({{unit0},{unit1,unit2},{unit2,unit0,unit3},{unit0,unit3,unit2,unit1}})[i%4+1]
    assert(select("#",brain:BuildPlatoon(list,makers,scale))==0)
    brain:BuildPlatoon({row},makers,nil)
    brain:BuildPlatoon(false,makers,1)
    brain:BuildPlatoon({row},false,1)
    result=result.."/"..inspect()
end
)lua";
inline constexpr const char* failures[]{
    "local ok,s=pcall(function() brain:CanBuildPlatoon({},{{}}) end) "
    "assert(not ok and string.find(s,'Expected a game object.',1,true))",
    "local ok,s=pcall(function() brain:CanBuildPlatoon({},{brain}) end) "
    "assert(not ok and string.find(s,'Incorrect type of game object.',1,true))"
};
inline U Flags(U i,U j) {
    if (i%5<2) return (i+j)%2;
    U x=(i*387791u+j*23011u+(i^j)*777133u)>>5;
    return x&(1|2|4|8|16|32);
}
inline U Allowed(U i) { return i%5 ? (i%19==1 ? 251:255) : 255; }
inline U Buildable(U i,U j) { return i%5==0 ? 255:((i*97331u+j*4127u)>>3)&255; }
inline U Restricted(U i,U j) { return i%5<2 ? 0:((i*256763u+j*7567u)>>7)&255; }
inline void Show(U n) { std::printf("%x ",n); }
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    int count=argc>1 ? std::atoi(argv[1]):512;
    for (int i=0;i<count;++i) d.Step(U(i));
    return 0;
}
} // namespace production
