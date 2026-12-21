#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace shieldpanels {
using U=std::uint32_t;
inline U Bits(float x) { U b;std::memcpy(&b,&x,4);return b; }
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U n) { std::printf(" %x",n); }
struct Sample {
    U seed,tick,start;
    bool again;
    float scale;
    float point[3];
    explicit Sample(U i) : seed(i*136711u+0x8a8bb0u),
        tick(i%13==0?~0u-i%53:i%11==0?0x80000000u+i:i*43697u),
        start(i%4==0?618:0),again(i%11==0),scale((int(i%37)-4)*.375f),
        point{float(int(seed%149)-74)*1.75f,float(int(seed%317)-158),float(int(seed%213)-106)*1.25f} {
        if (i%5==0) point[0]=point[1]=point[2]=0;
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U total=argc>1?U(std::strtoul(argv[1],nullptr,10)):256;
    for (U i=0;i<total;++i) {
        Sample s(i);
        Driver d(s);
        std::printf("%u",i);
        d.Vector();
        d.Create();
        if (s.again) d.Create();
        d.Trace(true);
        d.Impact(s.point,s.tick+13);
        d.Impact(s.point,s.tick+26);
        d.Tick(s.tick+40);d.Trace(false);
        d.Tick(s.tick+41);d.Trace(false);
        d.Clear();d.Trace(false);
        for (U j=0;j<8;++j) {
            float point[]{s.point[0]+j,s.point[1]-float(j*j),s.point[2]+float(j*31)};
            d.Impact(point,s.tick+80+j);
        }
        d.Trace(true);
        d.Tick(s.tick+127);d.Trace(false);
        d.Tick(s.tick+128);d.Trace(false);
        std::putchar('\n');
    }
    return 0;
}
} // namespace shieldpanels
