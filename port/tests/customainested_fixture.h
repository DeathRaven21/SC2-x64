#pragma once
#include "customaiowners_fixture.h"

namespace customainested {
using namespace customaiowners;
inline U Bits(U i) { return i%5==1?0x7fae0200+i:0x3f110000+i; }
inline void Value(U key,U number,U preset) {
    std::printf(" %u:%08x/%08x",key,number,preset);
}
template<class Probe> int Run(int argc,char** argv) {
    const U trials=argc>1?U(std::atoi(argv[1])):512;
    floats::Random random{0xc406b0};
    for (U i=0;i<trials;++i) {
        Probe p(i);
        std::printf("%u",i);
        U n=(1u<<((i/2)%4+1))-1;
        p.Seed(n);
        p.Trace();
        if (!(i%2)) p.Copy();
        for (U j=0;j<4 && n;++j) {
            U a=random.Next()%n,b=a+1+random.Next()%(n-a);
            p.Erase(a,b);
            n-=b-a;
            p.Trace();
        }
        std::puts("");
    }
    return 0;
}
} // namespace customainested