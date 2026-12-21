#pragma once
#include "float_fixture.h"
#include "aniresource_fixture.h"

namespace materialize {
using anires::U;
using anires::Check;
using floats::Bits;
inline void Show(U v) { std::printf("%x ",v); }
inline const char* stats[]={"Units_Active","Units_History","Units_MassValue_Built",
                            "Units_EnergyValue_Built","Units_BeingBuilt","Experience_Earned"};
inline const char* upgrades[]={"UAA0123","Other","uAa0123","uaa0123",""};
inline constexpr char script[]=R"(
result=""
builder={label="Y"}
actor={
 OnAwardExperience=function(self,delta,total)
     if self==actor then result=result.."X"..delta..":"..total end
 end,
 OnHealthChanged=function(self,now,old) if self==actor then result=result.."H" end end,
 OnStopBeingBuilt=function(self,other,layer)
     if self==actor then result=result.."B"..(other and other.label or "N")..layer end
 end
}
)";
struct Sample {
    U n,layer;
    bool cap,commander,building,noDamage,blocked,abilities,builder,strategic,base,initial;
    float health,maxHealth,progress;
    explicit Sample(U i):n(i) {
        constexpr U layers[]={0,1,2,3,4,8,16,31};
        layer=layers[(i/11)%8];
        cap=i&1;commander=i&2;building=i%5!=3;noDamage=i&4;
        blocked=i%11==6;abilities=i&8;builder=i&16;strategic=i&32;base=i&64;initial=i&128;
        maxHealth=i%17 ? float(100+i%11):0.f;
        health=i%13==5 ? maxHealth*1.25f : maxHealth*float(i%8)*.125f;
        progress=float(i%7)*.125f;
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Sample s(i);
        Driver d(s);
        d.Upgrade("UaA0123",true);
        d.Upgrade("UNKNOWN",false);
        d.Upgrade("other",false);
        d.Upgrade(i&1?"":"uAA0123",false);
        d.Award(int(i%8)-3);
        d.Award(10);
        d.Apply(0.f,21);
        d.Apply(i%3==0?-.125f:.25f,22);
        d.Apply(-.2f,23);
        d.Apply(i%9==0?floats::FromBits(0x7fc0abcd):.9f,24);
        d.Apply(2.f,25);
        d.Apply(-0.f,26);
        d.Trace();
    }
    return 0;
}
} // namespace materialize
