#pragma once
#include "skirmres_fixture.h"

namespace completion {
using skirmres::Bits;
using skirmres::U;
using skirmres::Value;
constexpr const char* Init=R"lua(
brain={} other={} one={} two={} three={}
setmetatable(brain,{__index=moho.aibrain_methods})
function complete(unit)
    assert(select("#",brain:StrategicManagerUnitComplete(unit))==0)
end
)lua";
constexpr const char* Names[]{"one","two","three"};
constexpr U Ordinals[]{37,44,91};
inline float X(U i,U j) {
    constexpr float positions[]{0.f,25.f,24.999f,26.f,1.f,51.f,-24.f,12.5f};
    return positions[(i+3*j)%8];
}
inline const char* Tech(U i) { return i%3==0 ? "Tier1":i%3==1 ? "tier1":"Tier2"; }
template<class Fixture> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):256;
    Fixture f;
    for (U i=0;i<n;++i) {
        f.Prepare(i);
        for (U j=0;j<3;++j) {
            f.Complete((j+i)%3);
            f.Dump();
        }
        f.Unlock(Tech(i));
        f.Dump();
        for (U j=0;j<3;++j) {
            f.Destroy((i+2-j)%3);
            f.Dump();
        }
        std::puts("");
    }
    return 0;
}
} // namespace completion
