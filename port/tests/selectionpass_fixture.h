#pragma once
#include "float_fixture.h"
#include <cstdlib>

namespace indicators {
using U=std::uint32_t;
using floats::Print;
constexpr U ids[]{1,2,0x100003,0x100004,0x200005,0x300006,0xff00007};
struct Pulse {
    int source;
    bool visible;
    float elapsed,phase,on,off,duration;
};
struct Sample {
    U selected,additional,highlighted,flags,selectable;
    int hover;
    bool enabled,extra,focus;
    float fraction,seconds,scale;
    Pulse pulses[3];
    unsigned count;
};
inline void Event(U id,float fraction,float scale) {
    std::printf("draw ");
    Print(id);Print(fraction);Print(scale);
}
inline void State(U id,U visible,float elapsed,float phase) {
    std::printf("flash ");
    Print(id);Print(visible);Print(elapsed);Print(phase);
}
template<class Check> int Run(int argc,char** argv,Check check) {
    int n=argc>1 ? std::atoi(argv[1]) : 512;
    floats::Random rng{0x54d7abbu};
    for (int i=0;i<n;++i) {
        Sample t{};
        t.selected=i%5 ? rng.Next()%128 : 0;
        t.additional=i%7 ? 0 : rng.Next()%128;
        t.highlighted=i%3 ? rng.Next()%128 : 0;
        t.flags=rng.Next();
        t.selectable=rng.Next();
        t.hover=i%8-1;
        t.enabled=i%23!=0;
        t.extra=i%3!=1;
        t.focus=i%7!=1;
        t.fraction=float(i%13)/12;
        t.seconds=float(i%5)*.125f;
        t.scale=1+float(i%7)*.0625f;
        t.count=(i/5)%4;
        for (unsigned j=0;j<t.count;++j) {
            auto& p=t.pulses[j];
            p.source=int(rng.Next()%8)-1;
            p.visible=bool(rng.Next()&1);
            p.elapsed=float(rng.Next()%6)*.125f;
            p.phase=float(rng.Next()%3)*.125f;
            p.on=.25f;p.off=.125f;p.duration=.5f;
        }
        Print(U(i));
        check(t);
        std::puts("");
    }
    return 0;
}
} // namespace indicators
