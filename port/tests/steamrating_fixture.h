#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace steamrating {
using U=unsigned;
inline U Bits(float x) {
    U u;
    std::memcpy(&u,&x,4);
    return u;
}
template<class Driver>
int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    U seed=1337;
    auto next=[&] { return seed=seed*1664525+1013904223; };
    for (U i=0;i<count;++i) {
        float a=1000.0f+float(next()%20000000)/8192.0f;
        float b=1000.0f+float(next()%20000000)/8192.0f;
        switch ((i/2)%13) {
        case 0: a=b=1000;break;
        case 1: b=a;break;
        case 2: b=a+400;break;
        case 3: b=a-400;break;
        case 4: b=a+0.00048828125f;break;
        case 5: b=1000;break;
        case 6: a=1000;break;
        case 7: b=15000;break;
        case 8: a=15000;break;
        }
        Driver d;
        std::printf("%u %08x.%u",i,Bits(d.Mean()),d.Count());
        for (U j=0;j<=i%9;++j) {
            float before=a;
            d.Pair(a,b,(i&1)!=0);
            d.Add(a-before);
            std::printf(" %08x.%08x.%08x.%u",Bits(a),Bits(b),Bits(d.Mean()),d.Count());
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace steamrating
