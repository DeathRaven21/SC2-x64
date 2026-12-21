#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace guardunit {
using U=std::uint32_t;
constexpr U n=8;
inline void Check(bool v) { if (!v) std::abort(); }
inline void Show(U v) { std::printf("%x,",unsigned(v)); }
template<class Actors>
int Run(int argc,char** argv) {
    U seed=0xc5e11;
    auto next=[&]{seed=seed*1664525u+1013904223u;return seed;};
    for (int i=0;i<(argc>1?std::atoi(argv[1]):256);++i) {
        Actors a;
        for (U j=0;j<n;++j) a.Init(j,next());
        a.Front(i%5);
        for (U j=0;j<n;++j) a.Direct(j);
        a.Direct(n);
        for (U j=1;j<n;++j) {
            a.Set(j,0,true);a.Set(j,0,true);a.Set(j,1,false);
        }
        a.Dump();
        for (U j=0;j<64;++j) {
            U v=next();
            if (j%3==0) a.Form(v%n);
            a.Set((v>>4)%n,(v>>12)%(n+1),v>>31);
            if (j%16==15) a.Dump();
        }
        for (U j=0;j<n;++j) {
            a.Set(j,n,true);a.Set(j,n,false);a.Release(j);
        }
        a.Dump();std::puts("");
    }
    return 0;
}
} // namespace guardunit
