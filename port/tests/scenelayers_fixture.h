#pragma once
#include "float_fixture.h"
#include <algorithm>
#include <cstdlib>
#include <vector>

namespace scenelayers {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"scene layers at %d\n",line);std::abort(); }
}
constexpr U maxSize=112;
inline void Count(U n,U capacity) { std::printf(" %u/%u",n,capacity); }
inline void Id(U id) { std::printf(".%u",id); }
template<class Probe> int Run(int argc,char** argv) {
    const U trials=argc>1?U(std::atoi(argv[1])):512;
    Probe::Setup();
    floats::Random random{0xb210f0};
    for (U i=0;i<trials;++i) {
        Probe p;
        U n=i%maxSize;
        std::printf("%u",i);
        for (U j=0;j<n;++j) {
            U k=random.Next();
            int order=i%5==0?0:i%5==1?-int(j):i%5==2?int(k):int(k%9)-4;
            p.Set(j,order);
            p.Add(j);
        }
        p.Append(n);
        p.Trace();
        for (U j=0;j<4;++j) p.Raise(random.Next()%(n+1));
        p.Trace();
        p.Reorder(int(i%3),random.Next());
        p.Trace();
        p.Remove(n);
        p.Remove(maxSize);
        if (n) {
            U first=random.Next()%n;
            p.Remove(first);
            if (n>1) p.Remove((first+1)%n);
        }
        p.Trace();
        std::puts("");
    }
    Probe::Limits();
    return 0;
}
} // namespace scenelayers