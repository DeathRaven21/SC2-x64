#pragma once
#include "float_fixture.h"
namespace navspeed {
using U=std::uint32_t;
constexpr U maxEntries=64;
inline void Out(U x) { std::printf("%x,",x); }
struct Trial {
    U n,speed[maxEntries],initial[maxEntries];
    explicit Trial(U i) : n(i%(maxEntries+1)) {
        floats::Random rng{0xb40280+i*7919u};
        for (U j=0;j<n;++j) {
            U special[]{0,0x80000000u,0x7f800000u,0xff800000u,0x7fc00042u,0xff812345u};
            U bits=rng.Next();
            switch (i%7) {
            case 0: speed[j]=bits;break;
            case 1: speed[j]=floats::Bits(float(j));break;
            case 2: speed[j]=floats::Bits(-float(j));break;
            case 3: speed[j]=special[bits%6];break;
            case 4: speed[j]=j==0?0x7f821234u:bits;break;
            default:speed[j]=floats::Bits(float(bits%8)*.75f);break;
            }
            initial[j]=rng.Next()%512;
        }
    }
};
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):4096;
    for (U i=0;i<count;++i) {
        std::printf("%u ",i);
        Trial d(i);
        T test;
        test.Table(d);
        test.Group(d);
        std::putchar('\n');
    }
    return 0;
}
} // namespace navspeed
