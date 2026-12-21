#pragma once
#include "float_fixture.h"

namespace weaponorder {
using U=std::uint32_t;
using floats::Print;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline constexpr const char* setup=R"(
result=''
owner={OnNukeLaunched=function(self)
    if self==owner then result=result..'N' end end}
weapon={
  OnGotTarget=function(self) if self==weapon then result=result..'G' end end,
  OnLostTarget=function(self) if self==weapon then result=result..'L' end end,
  OnHaltFire=function(self) if self==weapon then result=result..'H' end end,
  OnFire=function(self) if self==weapon then result=result..'F' end end
}
)";
struct Order {
    bool useHost,disabled,interrupt,knockback,outside;
    float x,z;
    unsigned start;
    Order(unsigned i,unsigned a) {
        useHost=i&1;disabled=i%11==0;interrupt=i%7==0;knockback=i%5==0;
        outside=i%13==0;
        start=(a>>8)%5;
        x=outside ? 24.f:float(1+a%5);
        z=float(1+(a>>16)%5);
    }
};
template<class T> int Cases(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):512;
    floats::Random rng{0x6d65b0};
    T test;
    for (int i=0;i<n;++i) {
        Order order(i,rng.Next());
        test.Begin(order);
        for (unsigned j=0;j<(order.interrupt?order.start+2:order.start+8);++j) {
            test.Tick(j<order.start || (j>order.start && j<=order.start+4));
            test.Trace();
        }
        test.Cancel();
        test.Trace();
        test.Events();
        std::putchar('\n');
    }
    test.Digest();
    return 0;
}
} // namespace weaponorder
