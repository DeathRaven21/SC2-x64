#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace cmdevents {
using U=std::uint32_t;
inline void Require(bool b) { if (!b) std::abort(); }
inline constexpr const char* setup=R"lua(
result = ''
current = {False=false}
local methods = {}
function methods:OnUnitJump(value)
    assert(self == current and type(value) == 'boolean')
    result = result .. (value and 'J' or 'j')
    return 1, 2
end
function methods:OnNukeLaunched()
    assert(self == current)
    result = result .. 'F'
    return 1, 2, {}
end
function methods:OnMotionVertEventChange(value,old)
    assert(self == current)
    result = result .. '-' .. tostring(value) .. '/' .. tostring(old)
    return self
end
function methods:Finish(...)
    result = result .. 'D'
    DropNative()
    result = result .. 'E'
end
function methods:Fail()
    error('expected')
end
setmetatable(current,{__index=methods})
)lua";
template<class Runner> int Cases(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):256;
    for (int i=0;i<n;++i) {
        Runner vm;
        const char* words[]{"Top","Bottom","Up","Down","Hover","",nullptr};
        for (int k=0;k<=i%7;++k) {
            vm.Jump(k==3?"Missing":k==5?"False":"OnUnitJump",bool((i+k)&1));
            vm.Fire(k==2?"Missing":k==4?"False":"OnNukeLaunched");
            vm.Change(k==1?"False":k==3?"Missing":"OnMotionVertEventChange",
                      words[(i+k)%7],words[(i+2*k+1)%7]);
        }
        if (i%3==2) vm.Jump("Finish",false);
        else if (i&1) vm.Change("Finish","next","old");
        else vm.Fire("Finish");
        vm.Trace();
    }
    return 0;
}
} // namespace cmdevents
