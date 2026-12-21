#pragma once
#include "float_fixture.h"

namespace impacttest {
using U=std::uint32_t;
using floats::Print;
#define Check(ok) do { if (!(ok)) { std::fprintf(stderr,"weaponimpact %s:%d: %s\n",__FILE__,__LINE__,#ok);std::abort(); } } while (false)
struct Sample {
    U bits,mode,event,misses,tries,shots,index;
    bool Bit(unsigned n) const { return bits&(1u<<n); }
    Sample(U i,U random) : bits(random),mode(i%3),event((i/3)%4),tries((i%13)-1),
                           shots((i%9)-1),index((random>>4)%3) {
        constexpr U counts[]{0,1,4,5,6,9,10,11,0x7fffffff,~0u};
        misses=counts[(i/12)%10];
        if (Bit(8)) { // Exercise both thresholds with several consecutive misses.
            mode=i%2;event=1;index=Bit(9)?0:1;
            bits=(bits|0x4007)&~0x7c00u;
        }
    }
    float Delta(unsigned n) const { return Bit(n) ? Bit(3)?-0.f:1.f : 0.f; }
};

template<class T> int Cases(int argc,char** argv) {
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):4096;
    floats::Random rng{0x6971d0};
    T test;
    for (unsigned i=0;i<n;++i) {
        Sample sample(i,rng.Next());
        test.Prepare(sample);
        for (U j=0;j<3;++j) test.Event(sample.mode,sample.event);
        std::putchar('\n');
    }
    test.Digest();
    return 0;
}
} // namespace impacttest