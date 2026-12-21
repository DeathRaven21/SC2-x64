#pragma once
#include "buildprogress_fixture.h"

namespace materialprop {
using namespace buildprogress;
inline constexpr char callbacks[]=R"(
wreck={BeingReclaimed=function() result=result.."B" end,
       OnReclaimed=function() result=result.."R" end}
)";
struct Trial : Sample {
    explicit Trial(U n):Sample(n) {}
    float Current() const { return (int(n%13)-2)*.125f; }
    float HP() const { return (int(n%17)-3)*2.75f; }
    float Max() const { return n%23?33.f:0.f; }
    float Step() const { return (int(n/13%11)-5)*.1875f; }
};
template<class D> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U n=0;n<count;++n) {
        anires::sequence=n;
        std::printf("%u ",n);
        Trial q(n);
        D d(q);
        d.Step(q);
        d.Trace();
    }
    return 0;
}
} // namespace materialprop
