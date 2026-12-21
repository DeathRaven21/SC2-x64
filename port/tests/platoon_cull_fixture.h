#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace platooncull {
using U=std::uint32_t;
constexpr const char* setup=R"lua(
brain,other={},{}
setmetatable(brain,{__index=moho.aibrain_methods})
local proto={}
proto.__index=proto
function import(path)
    assert(path=='/lua/ai/platoon.lua')
    return {Platoon=proto}
end
function proto:OnCreate(plan)
    self.plan=plan
end
result=''
function proto:OnDestroy()
    local tag=brain:GetPlatoonUniquelyNamed('Test Group') and '+' or '-'
    result=result..tag..self.plan
end
)lua";
constexpr U units=3;
inline U Count(U n) { return n%4 ? n%7 : 11; }
inline U Kind(U n,U i) { return (n+i*2)%6; }
inline U State(U n,U i) { return (n/2+i*3)%7; }
inline bool Named(U n) { return n&1; }
inline bool Automatic(U n) { return n&2; }
inline bool Empty(U n) { return n&4; }
template<class Driver> int Run(int argc,char** argv) {
    Driver scene;
    auto n=argc>1 ? U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        scene.Case(i);
        std::puts("");
    }
    return 0;
}
} // namespace platooncull
