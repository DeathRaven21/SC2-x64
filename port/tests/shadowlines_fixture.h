#pragma once
#include "shadowfit_fixture.h"
#include <cfloat>

namespace lines {
using namespace fitcase;
using U=unsigned;
inline void Check(bool good) { if (!good) std::abort(); }
template<class Host> int Run(int argc,char** argv) {
    int count=argc>1 ? std::atoi(argv[1]):1024;
    floats::Random rng{0x30109u};
    auto next=[&] { return rng.Value()*.01f; };
    for (int i=0;i<count;++i) {
        std::printf("%d ",i);
        Points poly;
        for (auto& p:poly) p={next(),next()};
        Host::Hull(poly);
        auto a=poly[0],b=poly[1],c=poly[2],d=poly[3];
        Host::Project(a,b,c,d);
        switch (i%9) {
        case 1: b=a; break;
        case 2: a.x=0;b.x=FLT_EPSILON*.5f; break;
        case 3: a.x=0;b.x=FLT_EPSILON; break;
        case 4: c=a;d=b; break;
        case 5: a.x=b.x=1;c.x=d.x=2; break;
        case 6: a.y=b.y=c.y=d.y=1; break;
        }
        Host::Lines(a,b,c,d);
        std::puts("");
    }
    return 0;
}
} // namespace lines
