#pragma once
#include "float_fixture.h"
#include "aniresource_fixture.h"

namespace experience {
using anires::Check;
using anires::U;
using floats::Bits;
inline void Show(U word) { std::printf("%x ",word); }
constexpr U count=6;
inline const char* names[count]={"a","b","c","d","e","f"};
inline constexpr char script[]=R"(
result=""
function actor(id)
 return {OnAwardExperience=function(self,delta,total)
  result=result..id..delta..":"..total..";"
 end}
end
a,b,c,d,e,f=actor("a"),actor("b"),actor("c"),actor("d"),actor("e"),actor("f")
)";
struct Sample {
    struct Attacker {
        float x,y,z,factor;
        bool enabled,table,blocked;
        U initial;
    } source[count];
    U mode,value,decay;
    float radius;
    explicit Sample(U n) {
        floats::Random rnd{n+0xb7717};
        mode=n%17==16?3:n%3;
        value=n%13==10?0:n%13==11?0xfedcba98:n%13==12?1:1+rnd.Next()%137;
        constexpr int ages[]={0,3,9,10,11,75,150,-1};
        decay=ages[(n/3)%8];
        radius=n%5==3?0.f:n%5==2?-5.f:n%5==1?5.f:50.f;
        for (U k=0;k<count;++k) {
            auto& p=source[k];
            p.x=k==1?3.f:float(k*2);p.y=k==1?4.f:float(k/2);p.z=k==1?0.f:float(k);
            constexpr float multipliers[]={1,0,1.125f,.5f,1.75f,-.5f,.1f,1.f/3};
            p.factor=n%7?multipliers[rnd.Next()%8]:1;
            p.enabled=(n+k)%7!=2;
            p.table=(n+k)%11!=6;
            p.blocked=(n+k)%13==9;
            p.initial=(n+k)%19==4?0xfffffff0:10*k;
        }
    }
};

template<class Driver> int Cases(int argc,char** argv) {
    U limit=argc>1?std::atoi(argv[1]):2048;
    for (U n=0;n<limit;++n) {
        const Sample q(n);
        Driver d(q);
        Show(n);
        U tick=n%4==2?0x7ffffff8:n%4==3?0xfffffff8:22;
        floats::Random rnd{n+0x71874};
        for (U k=0;k<12;++k) {
            if (k==5 && n%4==2) d.Dead(1,true);
            if (k==6 && n%4==2) d.Dead(1,false);
            if (k==8 && n%5==3) d.Invalidate(2);
            U source=k<count?k:rnd.Next()%(count+1);
            if (k==6 && n%4==1) { tick+=180;source=0; }
            float amount=n%9==0?0.f:n%9==1?1.f:n%9==2?float(int(k%3)-1):float(rnd.Next()%501)/7.f;
            d.Hit(tick,source,amount);
            if (k==0 || k==5 || k==6 || k==11) d.Trace();
            tick+=n%3==2?1:rnd.Next()%4;
        }
        U killer=n/3%(count+1);
        if (n%17==0) d.Dead(killer%count,true);
        if (!q.mode && n%5==0) killer=count+1;
        d.Award(tick,killer);d.Trace();
        d.Award(tick+q.decay+1,killer);d.Trace();
        d.Result();
    }
    return 0;
}
} // namespace experience
