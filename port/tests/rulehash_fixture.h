#pragma once
#include "float_fixture.h"
#include <algorithm>
#include <vector>

namespace rulehash {
using U=std::uint32_t;
inline void Require(bool test) { if (!test) std::abort(); }
struct alignas(32) Token { unsigned char pad[32]; };
inline Token tokens[2100];
inline U Index(void* token) { return U(static_cast<Token*>(token)-tokens); }

template<class Map> void Trial(Map& map,U round) {
    constexpr unsigned sizes[]={0,1,7,8,25,31,32,33,34,255,256,257,258,2048,2049,67};
    const unsigned n=sizes[(round/3)%16];
    floats::Random rng{0x5d2db0+round};
    constexpr U fixed[]={0,0xffffffffu,0xdeadbeef,0x5eadbeef,1,0x80000001,0x80000000u};
    for (U i=0;i<n;++i) {
        U key=i<std::size(fixed) ? fixed[i] : rng.Next();
        map.Insert(key,tokens+i);
        if (!(i%11)) map.Insert(key,tokens+n);
    }
    map.Print();
    std::putchar('\n');
}
template<class Catalog> void Teardown(U round) {
    floats::Random rng{0x5b3e00+round};
    Catalog owned;
    unsigned count=round%81;
    for (unsigned i=0;i<count;++i)
        for (U kind=0;kind<3;++kind) owned.Add(kind,rng.Next(),kind*100+i);
}
}
