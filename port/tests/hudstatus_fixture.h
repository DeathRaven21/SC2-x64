#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace hudstatus {
using U=std::uint32_t;
struct Frame {
    int tick;
    float fraction;
    float energy,mass,research;
    float energyRate,massRate,used,cap;
    bool observer,refresh;
};
static U Bits(float f) { U u; std::memcpy(&u,&f,4); return u; }
constexpr U full=0xffb34356;

template<class T> int Run(int count) {
    T player;
    U seed=56789;
    auto random=[&](int size) {seed=1664525*seed+1013904223; return int(seed>>8)%size;};
    for (int i=0;i<count;++i) {
        Frame f{};
        f.tick=i<200?i*600+i%3-1:random(720000);
        f.fraction=(i%8)*.125f;
        f.energy=(random(900000)-i%32)*.125f;
        f.mass=(random(800000)+i%32)*.125f;
        f.research=(random(51200)+i%3)*.00390625f;
        f.energyRate=(random(1600)-80)*.125f;
        f.massRate=(random(800)-40)*.0625f;
        f.used=(random(1600)+1)*.25f;
        f.cap=300;
        f.observer=i%7==6;
        f.refresh=(i%5)!=4;
        if (i%16==0) { f.energyRate=0; f.massRate=0; f.used=f.cap; f.research=99; }
        if (i%32==1) { f.energy=99999; f.mass=99999.25f; f.research=.5f; }
        if (i==0) f.tick=0;
        player.Update(f);
        std::printf("%d",i);
        for (int k=0;k<7;++k) std::printf(" %s",player.Text(k));
        std::printf(" %08x %08x %08x %08x\n",player.Color(3),player.Color(4),player.Color(5),player.Bar());
    }
    return 0;
}
} // namespace hudstatus
