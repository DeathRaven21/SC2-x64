#pragma once
#include "path_search.h"
#include <cmath>

namespace navcellray {
using namespace pathsearch;
struct Ray {
    Cell start,step,end;
    float x,z,dx,dz;
    B flags;
};
struct Trial {
    Cell a,b;
    B source,goal,flags;
    float x,z,X,Z,width;
    explicit Trial(U i) {
        U seed=0xb5a450+i*7919;
        auto next=[&] { seed=seed*1664525u+1013904223u;return seed>>8; };
        a=Point(next(),next());b=i%9?Point(next(),next()):a;
        if (i%7==0) b.x=a.x;
        if (i%11==0) b.z=a.z;
        source=i&15;goal=(i>>4)&15;flags=next();
        auto value=[&]() { return float(int(next()%32765)-16382)*.0625f; };
        x=value();z=value();X=i%7?value():x;Z=i%9?value():z;
        constexpr float widths[]{1.f,2.f,.25f,.3333333f,.999f,32.f,-.3f,.0001f,1.e-8f};
        width=widths[i%9];
        switch (i%251) {
        case 0: width=0;break;
        case 1: width=-0.f;break;
        case 2: width=NAN;break;
        case 3: width=INFINITY;break;
        case 4: x=INFINITY;break;
        case 5: z=-INFINITY;break;
        case 6: X=NAN;break;
        case 7: Z=NAN;break;
        case 8: x=z=X=Z=0;break;
        }
    }
};
template<class T> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):8192;
    for (U i=0;i<n;++i) {
        Trial d(i);
        Ray r{};
        float v[2]{};
        r.flags=d.flags;
        std::printf("%u %u %u",i,T::Direction(d,v),T::Turn(d));
        T::Init(d,r);
        std::printf(" %x %x %x %x %x %x %x %x %x %x\n",Bits(v[0]),Bits(v[1]),
            Pack(r.start),Pack(r.step),Pack(r.end),Bits(r.x),Bits(r.z),Bits(r.dx),Bits(r.dz),U(r.flags));
    }
    return 0;
}
} // namespace navcellray
