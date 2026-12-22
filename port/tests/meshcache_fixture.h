#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace meshcache {
using U=std::uint32_t;
inline U trial;
inline void Check(bool condition,unsigned line=__builtin_LINE()) {
    if (!condition) {
        std::fprintf(stderr,"meshcache %u line %u\n",trial,line);
        std::abort();
    }
}
constexpr U Count=64;
struct Id {
    U blueprint,material;
    bool animated;
    explicit Id(U index):blueprint(index/8),material((index/2)%4),animated(index&1) {}
};
template<class Driver> int Run(int argc,char** argv) {
    Driver::Setup();
    U seed=0x9e6f40;
    auto random=[&] { seed=seed*1664525+1013904223; return seed>>16; };
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (trial=0;trial<n;++trial) {
        Driver d;
        std::array<U,Count> order{};
        for (U i=0;i<Count;++i) order[i]=i;
        auto shuffle=[&] {
            for (U i=Count;i>1;--i) std::swap(order[i-1],order[random()%i]);
        };
        std::printf("%u",trial);
        if (trial%3) shuffle();
        for (auto i:order) {
            d.Compare(i,random()%Count);
            d.Get(i);
            if ((i&7)==7) d.Snapshot();
        }
        shuffle();
        for (auto i:order) {
            d.Get(i);
            if (i%3==1) d.Drop(i);
        }
        d.Snapshot();
        for (auto i:order) {
            if (i%3==1) d.Get(i);
            if (i%5==4) d.Refresh(i);
        }
        d.Snapshot();
        if (trial%4) shuffle();
        for (auto i:order) {
            d.Drop(i);
            if ((i&15)==10) d.Snapshot();
        }
        d.Snapshot();
        std::puts("");
    }
    Driver::Finish();
    return 0;
}
} // namespace meshcache
