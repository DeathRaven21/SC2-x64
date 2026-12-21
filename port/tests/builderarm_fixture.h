#pragma once
#include "scm_fixture.h"

namespace builderarm {
using U=std::uint32_t;
using scmtest::Check;
using floats::Bits;
using floats::Print;
struct V { float x,y,z; };
struct Limits { float ymin,ymax,ystep,pmin,pmax,pstep; };
inline void Show(U value) { std::printf("%x,",value); }
constexpr const char* init=R"lua(
unit={log=''}
function unit:OnStartBuilderTracking() self.log=self.log..'S' end
function unit:OnStopBuilderTracking() self.log=self.log..'T' end
unit.disabled=false
)lua";

template<class Driver> int Cases(U n) {
    Driver::Init();
    floats::Random rng{0x70d1b0};
    for (U k=0;k<n;++k) {
        scmtest::trial=k;
        scmtest::Generate(7*(k+1));
        Driver d;
        d.Configure(k);
        for (U j=0;j<7;++j) {
            V target{rng.Value(),rng.Value(),rng.Value()};
            if (j==0 || j==5) target={};
            if (j==2) target={0,0,1};
            if (j==3) target={-0.f,0,0};
            Limits limit{-180,180,.3f,-90,90,.3f};
            if (j==2) limit={-1,1,0,-.5f,.5f,0};
            if (j==4) limit={rng.Value(),rng.Value(),.05f,rng.Value(),rng.Value(),.125f};
            if (j==6) limit={3,3.1415927f,.001f,-12,-11,.001f};
            d.Tick(target,limit,j==4 && (k&1));
        }
        d.Finish();
        std::puts("");
    }
    Driver::Done();
    return 0;
}
} // namespace builderarm
