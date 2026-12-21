#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace pathmath {
using U=std::uint32_t;
inline U Bits(float v) {
    U result;
    std::memcpy(&result,&v,4);
    return result;
}
inline float Single(U value) {
    float result;
    std::memcpy(&result,&value,4);
    return result;
}
template<class Vec> void Pair(Vec v) {
    std::printf("%08x %08x ",Bits(v.x),Bits(v.y));
}
template<class Vec,class Apply> int Cases(int count,Apply apply) {
    U state=4132;
    auto value=[&]() {
        state=1664525*state+1013904223;
        return (int(state&65535)-32768)*.013f;
    };
    for (int i=0;i<count;++i) {
        Vec p{value(),value()},other{value(),value()};
        auto scale=value();
        switch (i%16) {
        case 0: p={0.f,-0.f}; break;
        case 1: p={3.f,-4.f}; scale=5.f; break;
        case 2: p={-3.f,4.f}; scale=-2.f; break;
        case 3: scale=0.f; break;
        case 4: p={Single(1),Single(0x80000002)}; break;
        case 5: p={1.e-18f,-3.e-21f}; break;
        case 6: p={3.e29f,-1.e20f}; break;
        case 7: p={Single(0x7fc00421),1.f}; break;
        case 8: p={Single(0x7f800000),1.f}; break;
        case 9: other={0.f,0.f}; break;
        }
        apply(p,other,scale);
        std::putchar('\n');
    }
    return 0;
}
} // namespace pathmath
