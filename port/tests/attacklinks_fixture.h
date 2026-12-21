#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace attacklinks {
using U=std::uint32_t;
constexpr U count=12;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Mark(U i) { std::putchar(int('A'+i)); }
template<class Host> int Cases(int n) {
    Host::Init();
    for (U i=0;i<unsigned(n);++i) {
        Host h;
        U seed=i+17;
        auto next=[&] { seed=seed*1664525+1013904223;return seed>>12; };
        for (U j=0;j<count;++j) h.Set(j,next()%4);
        h.Log();
        for (U j=0;j<14;++j) {
            U slot=next()%count;
            h.Copy(slot,j==0 ? slot:next()%count);
            h.Log();
        }
        h.Unwind(i%(count+1));
        std::putchar('\n');
    }
    return 0;
}
} // namespace attacklinks
