#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <array>

namespace treevectors {
using floats::Print;
using U=uint32_t;
using Small=std::array<U,4>;
using Large=std::array<U,8>;
struct Data {
    U words[16];
    Small small[9];
    Large large[9];
    gpg::Vector3 vector;
    float scale,tolerance;
    unsigned pos,cap,first,count;
};

void Test(const Data& t);

static int Run(int argc,char** argv) {
    const U count=argc>1 ? std::atoi(argv[1]) : 1024;
    floats::Random rng{0x496880};
    for (U i=0;i<count;++i) {
        Data t{};
        for (auto& word:t.words) word=rng.Next();
        for (auto& record:t.small) for (auto& word:record) word=rng.Next();
        for (auto& record:t.large) for (auto& word:record) word=rng.Next();
        t.vector={rng.Value(),rng.Value(),rng.Value()};
        t.scale=rng.Value();
        t.tolerance=rng.Value();
        switch (i%10) {
        case 0: t.scale=0; break;
        case 1: t.scale=-0.f; break;
        case 2: t.scale=floats::FromBits(0x7fc0ae01); break;
        case 3: t.tolerance=t.scale; break;
        case 4: t.scale=1.e-40f; break;
        case 5: t.vector={-0.f,0.f,1.f}; break;
        case 6: t.vector={rng.Finite(),rng.Finite(),rng.Finite()}; break;
        default: break;
        }
        t.pos=i%7;
        t.cap=((i/7)&1) ? 6 : 15;
        t.first=(i/14)%7;
        t.count=(i/98)%8;
        Test(t);
        std::puts("");
    }
    return 0;
}

template<class T>
static void PrintRange(const T* first,const T* last) {
    for (;first!=last;++first) Print(*first);
    std::putchar('|');
}

// The owning record in the original vector at 0x496fd0 is two words,
// a split float, one word and a separately allocated index list.
struct Header { U a,b; float split; U c; };
static Header GetHeader(const Data& t,unsigned i) {
    return {t.small[i][0],t.small[i][1],float(t.small[i][2]%1000),t.small[i][3]};
}
} // namespace treevectors
