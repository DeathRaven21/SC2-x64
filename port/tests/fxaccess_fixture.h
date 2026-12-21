#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <string>

namespace fxaccess {
using U=std::uint32_t;
inline void Check(bool b) { if (!b) std::abort(); }
inline void Changed(U slot,U count) { std::printf("(%u,%u)",slot,count); }
struct Case {
    U n,slot,texture;
    float f[4];
    gpg::Vector3 v;
    const char* name;
    Case(U index,floats::Random& random) : n(index),slot(index%9),texture(index%3) {
        for (auto& x:f) x=random.Finite();
        if (n%4==1) f[0]=floats::FromBits(0x7f800100+n);
        if (n%3==0) f[2]=floats::FromBits(0xff801000+n);
        if (n%7==0) f[1]=floats::FromBits(0x80000000);
        v={f[0],f[1],f[2]};
        static const char* names[]={"",nullptr,"short.dds","/textures/particle/long name.dds","123456789012345"};
        name=names[n%5];
    }
};
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1 ? std::atoi(argv[1]) : 1024;
    floats::Random random{0x7360f0};
    Driver d;
    for (U i=0;i<count;++i) {
        Case c(i,random);
        d.Defaults(c);
        d.Parameters(c);
        d.Texture(c);
        std::puts("");
    }
    return 0;
}
} // namespace fxaccess
