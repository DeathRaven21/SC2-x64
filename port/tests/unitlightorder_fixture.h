#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace lightorder {
using U=unsigned;
inline void Check(bool x) { if (!x) std::abort(); }
inline void Show(U n) { std::printf(" %u",n); }
inline U Bits(float f) { U bits;std::memcpy(&bits,&f,4);return bits; }
inline float Value(U bits) { float f;std::memcpy(&f,&bits,4);return f; }

template<class Host> int Cases(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):512;
    for (U trial=0;trial<count;++trial) {
        Host host;
        U size=(trial*47)%121,seed=trial;
        auto random=[&] { seed=seed*1664525+1013904223;return seed>>8; };
        std::printf("%u",trial);
        for (U i=0;i<size;++i) {
            U at=random()%(i+1);
            float radius=1.f+float(random()%21)*.25f;
            float distance=float(random()%65)*.125f;
            float alignment=(int(random()%17)-8)*.125f;
            if (trial%5==1) {
                radius=2.f;
                distance=float(i%3);
                alignment=0;
            }
            if (trial%20==3 && i%11==0)
                alignment=Value(i%2?0x7f800001:0xff800000);
            host.Insert(i,at,radius,distance,alignment);
        }
        host.Snapshot();
        if (trial%4==3) {
            host.Heap();
            host.Snapshot();
            host.Drain();
        } else host.Sort(trial%4==0?0:trial%4==1?1:size);
        host.Snapshot();
        std::puts("");
    }
    Host::Limits();
    return 0;
}
} // namespace lightorder