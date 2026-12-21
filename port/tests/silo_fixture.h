#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace silo {
using U=std::uint32_t;
inline void Check(bool x) { if (!x) std::abort(); }
inline U Bits(float f) { U n;std::memcpy(&n,&f,4);return n; }
inline void Show(U v) { std::printf("%x ",v); }
inline const char* names[]={"first","second","third","last"};
constexpr char setup[]=R"(
result=""
first={tag="1"} second={tag="2"} third={tag="3"} last={tag="4"}
current={
    OnSiloBuildStart=function(self,w) if self==current then result=result.."S"..w.tag end end,
    OnSiloBuildEnd=function(self,w) if self==current then result=result.."E"..w.tag end end,
    OnNukeArmed=function(self,w) if self==current then result=result.."A"..w.tag end end
}
)";
struct Weapon {
    bool ammo,nuke,anti,enabled,projectile;
    int initial,capacity;
    float seconds;
    Weapon(U i,U k) {
        U bits=i*123456789u+12312345u*k;
        ammo=(bits%11)!=0;
        nuke=k==2 || (k==3 && (bits&4));
        anti=k==1 || (k==3 && (bits&8));
        enabled=(bits%7)!=0;
        projectile=(bits%9)!=0;
        initial=int((bits>>8)%6)-2;
        capacity=1+int((bits>>5)%4);
        constexpr float times[]={.1f,.29f,.5f,.17f,.02f,1.f,0,-.4f};
        seconds=times[(bits>>12)%8];
        if (bits%29==1) {
            U nan=0x7fc00123;
            std::memcpy(&seconds,&nan,4);
        }
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    unsigned n=argc>1?std::atoi(argv[1]):1;
    for (unsigned i=0;i<n;++i) {
        Driver d(i);
        Show(i);
        d.Probe();
        if (i%4!=0) {
            for (int k=0;k<4;++k) {
                int slot=(i+k)%3;
                if (!k && i%3==0) d.Add(slot,-3);
                d.Build(slot);
            }
        }
        d.Probe();
        for (int t=0;t<27;++t) {
            // Stir all four early returns and enter cancellation from each stage.
            int blocked=(t>=7 && t<11) ? t-6 : 0;
            if (t==int(i%7) && (i%4)==2) d.Cancel();
            if (t==4 && i%8==3) d.Refresh(false);
            if (t==12 && i%8==3) d.Refresh(true);
            if (t==14 && (i&4)) d.Build(i%3);
            if (t==17 && (i&16)) d.Add(i%3,4);
            if (t==20 && (i&32)) d.Cancel();
            d.Tick(blocked);
            d.Probe();
        }
        d.Trace();
    }
    return 0;
}
} // namespace silo
