#pragma once
#include "float_fixture.h"

// Repeat the same finite inputs under the standalone CRT and simulation
// modes. The inputs use binary fractions so generating a case is exact.
namespace simprecision {
struct Case {
    unsigned seed;
    float a,b,x,z,limit;
    float vector[3],rotation[4];
    std::uint16_t heights[12];
};
void Compare(const Case& c);
inline int Run(int count) {
    floats::Random rng{0x5c2b15e7u};
    auto component=[&](){return (int(rng.Next()%8193)-4096)*0x1p-12f;};
    for (int i=0;i<count;++i) {
        Case c{};
        c.seed=rng.Next();
        c.a=component()*15.f;
        c.b=component()*9.f;
        c.x=component()*2.f+1.5f;
        c.z=component()*2.f+1.f;
        c.limit=float(rng.Next()%8192)*0x1p-12f;
        for (float& v:c.vector) v=component()*1.25f;
        for (float& v:c.rotation) v=component();
        for (auto& value:c.heights) value=std::uint16_t(rng.Next()%8192);
        if (!(i%31)) c.vector[0]=c.vector[1]=c.vector[2]=0;
        if (!(i%41)) c.rotation[0]=i%82 ? -1.f : 1.f;
        if (!(i%71)) c.rotation[1]=c.rotation[2]=c.rotation[3]=0;
        Compare(c);
        std::putchar('\n');
    }
    return 0;
}
}
