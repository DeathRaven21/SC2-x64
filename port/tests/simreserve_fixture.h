#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace simreserve {
using U=std::uint32_t;
inline void Check(bool condition) { if (!condition) std::abort(); }
inline void Show(U x) { std::printf("%x,",x); }

template<class Vectors>
int Cases(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Vectors v;
        U n=i%29,spare=(i/29)%4;
        v.Reserve(n+spare);
        for (U j=0;j<n;++j) v.Append((i+5*j)%7);
        v.Trace();
        v.Reserve(n);
        v.Trace();
        v.Reserve(n+spare+1+i%9);
        v.Trace();
        v.Swap(i%2);
        v.Trace();
        std::putchar('\n');
    }
    Vectors::Exceptions();
    return 0;
}
} // namespace simreserve
