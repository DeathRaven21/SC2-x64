#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace cmdgoal {
using U=std::uint32_t;
struct Data {
    unsigned sizes[2];
    bool alternate,flag;
    float pos[3],physics[4],margin;
    int area[4],other[4];
    explicit Data(U round) {
        U seed=0x80b870+round;
        auto next=[&]() { return seed=seed*1664525+1013904223; };
        auto point=[&]() { return float(int((next()>>12)%84)-8)*.25f; };
        for (auto& s:sizes) s=(next()>>8)&0x0f0f;
        alternate=round&1;
        flag=round&2;
        for (auto& p:pos) p=point();
        for (auto& p:physics) p=point();
        if (round&4) physics[2]=0;
        if (round&8) physics[3]=0;
        for (auto& i:area) i=int(next());
        for (auto& i:other) i=int(next());
        margin=point()*.25f;
        constexpr float nan=std::numeric_limits<float>::quiet_NaN();
        switch (round%19) {
        case 0: pos[0]=16;pos[2]=2;margin=0;break;
        case 1: pos[0]=14;pos[2]=6;margin=0;break;
        case 2: pos[0]=0;pos[2]=8;margin=0;break;
        case 3: pos[0]=15.999999046325684f;pos[2]=4;margin=.0000005f;break;
        case 4: pos[0]=2;pos[2]=1;margin=0;break;
        case 5: margin=nan;break;
        case 6: pos[0]=-32768;pos[2]=32767;break;
        }
    }
};
inline U Bits(float f) { U n;std::memcpy(&n,&f,4);return n; }
inline void Dump(const void* p,unsigned bytes) {
    auto* b=static_cast<const unsigned char*>(p);
    for (unsigned i=0;i<bytes;++i) std::printf("%02x",b[i]);
}
template<class Runner> int Cases(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) {
        Data d(i);
        Runner r(d);
        r.Trace(d);
        std::putchar('\n');
    }
    return 0;
}
} // namespace cmdgoal
