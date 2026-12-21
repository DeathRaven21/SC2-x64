#pragma once
#include "float_fixture.h"
#include <initializer_list>

namespace firetask {
using U=std::uint32_t;
using floats::Print;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline constexpr const char* setup=R"(
result=''
weapon={
  OnEnableWeapon=function(self,v) if self==weapon then result=result..(v and 'E' or 'D') end end,
  OnFire=function(self) if self==weapon then result=result..'F' end end
}
)";
struct Sample {
    U i,state,ticks;
    float rate;
    bool enabled,manual,active,ready,clear,ammo,busy,valid,inRange;
    Sample(U index,U a) {
        i=index;state=(a>>8)%3;ticks=(a>>15)%4;
        float rates[]={1,2,3,4,5,10,20,.5f,0,-3};
        rate=rates[index%10];
        enabled=a&1;manual=a&2;active=a&4;ready=a&8;clear=a&16;ammo=a&32;
        busy=i%5==0;valid=i%7!=0;inRange=i%11!=0;
        if (i%4==0) {
            state=i%8 ? 0:2;enabled=active=ready=valid=inRange=ammo=true;
            busy=false;clear=i%24!=0;ticks=0;rate=rates[(i/4)%10];
        }
    }
};
template<class T> int Cases(int argc,char** argv) {
    int n=argc>1 ? std::atoi(argv[1]):1024;
    floats::Random rng{0x8a88a2};
    T test;
    test.Label(nullptr);
    test.Label("Small");
    test.Label("Long artillery weapon label");
    for (int i=0;i<n;++i) {
        Sample s(i,rng.Next());
        test.Reset(s);
        test.Enable(s.enabled);
        test.Trace();
        test.Execute();
        for (int j=0;j<4;++j) { test.Tick();test.Trace(); }
        test.Enable(!s.enabled);
        test.Tick();test.Trace();
        test.Events();
        std::putchar('\n');
    }
    return 0;
}
} // namespace firetask
