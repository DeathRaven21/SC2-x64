#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include "../include/gpg/Rect.h"
#include <array>

namespace simcoords {
using gpg::Vector3;
using gpg::Rect2i;
using U=uint32_t;
using floats::Bits;
using floats::Print;
inline void Check(bool ok) { if (!ok) std::abort(); }

struct Input {
    static constexpr int w=28,h=21;
    std::array<uint16_t,w*h> heights;
    float water,x,z;
    bool wet;
    int layers,sx,sz;
    int16_t cx,cz;
    uint8_t width,height,caps,flags;
    unsigned change;
};

template<class F>
int Run(int argc,char** argv,F test) {
    U n=argc>1?U(std::atoi(argv[1])):4096;
    floats::Random rng{0x5418b0};
    for (U i=0;i<n;++i) {
        Input s;
        for (auto& v:s.heights) v=uint16_t(rng.Next());
        s.wet=i%4!=0;
        s.water=(i%13)?float(rng.Next()%600):floats::FromBits(0x7fc00000);
        s.layers=(i%3)?int(rng.Next()&127):0;
        s.width=uint8_t(rng.Next()&((i%7)?15:255));
        s.height=uint8_t(rng.Next()&((i%7)?15:255));
        s.caps=uint8_t(rng.Next()&127);
        s.flags=uint8_t(rng.Next());
        s.change=i%17;
        auto coord=[&] {
            switch (i%10) {
            case 0: return float(int(rng.Next()%85)-25)*.5f;
            case 1: return float(int(rng.Next()%200000)-100000);
            case 2: return rng.Next()&1 ? 0x1p35f:-0x1p35f;
            case 3: return -0.f;
            case 4: return float(int(rng.Next()%5001)-2000)*.01f;
            default: return float(rng.Next()%5000001)/250000;
            }
        };
        s.x=coord();
        s.z=coord();
        auto size=[&] { return i%11 ? int(rng.Next()%60)-15:int(rng.Next()); };
        s.sx=size();
        s.sz=size();
        auto cell=[&] { return int16_t((i%6)?int(rng.Next()%24)-3:int(rng.Next())); };
        s.cx=cell();
        s.cz=cell();
        test(s);
        std::putchar('\n');
    }
    return 0;
}
} // namespace simcoords
