#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace reconcreate {
using U=unsigned;
inline void Check(bool x) { if (!x) std::abort(); }
inline void Print(U x) { std::printf(" %x",x); }
inline U Bits(float x) { U v;std::memcpy(&v,&x,4);return v; }
inline const char* script=R"(
calls=0
function import(path)
    assert(path=='/lua/sim/Blip.lua')
    calls=calls+1
    local cls={}
    cls.__index=cls
    function cls:OnLayerChange() error('initial layer should be copied directly') end
    return {Blip=cls}
end
)";
struct Case {
    U i;
    U seed=0x288bc18u+i*0x7fc85a1u;
    U low=(i%7)*2,high=low+(i%9==0?0:14);
    U layer=1u<<(i%5),lightCount=i%4;
    bool mobile=(i&1)!=0,animated=(i&2)!=0,dead=(i&4)!=0,firstFake=(i&8)!=0;
};
template<class Driver> int Run(int n) {
    for (U i=0;i<U(n);++i) {
        Case c{i}; std::printf("%u",i);
        {
            Driver d(c);
            d.Shell();
            auto a=d.Acquire(0,c.firstFake);
            auto b=d.Acquire(0,!c.firstFake);
            auto other=d.Acquire(0,true);
            Check(d.Acquire(1,c.firstFake)==a);
            Check(d.Acquire(1,!c.firstFake)==b);
            d.Show(a);d.Show(b);d.Show(other);
            d.Remove(a,0);d.Remove(other,0);d.Remove(b,0);
            d.Remove(a,1);d.Remove(b,1);
            d.Finish();
        }
        std::puts("");
    }
    return 0;
}
} // namespace reconcreate
