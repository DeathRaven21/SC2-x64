#pragma once
#include "float_fixture.h"
#include "../include/gpg/Collision.h"
#include "../include/gpg/Rect.h"
#include <cmath>

namespace heighttrace {
using floats::Print;
using U=uint32_t;
using gpg::Vector3;

template<class Map,class Ray,class Test>
int Run(int argc,char** argv,Test test) {
    unsigned count=argc>1 ? std::atoi(argv[1]) : 8192;
    floats::Random rng{0x49ee50};
    auto scalar=[&] { return float(int(rng.Next()%2049)-1024)/1024; };
    auto vector=[&] { return Vector3{scalar(),scalar(),scalar()}; };
    for (unsigned i=0;i<count;++i) {
        int x=1<<(rng.Next()%6),z=1<<(rng.Next()%6);
        if (x==1 && z==1) x=2;
        Map m(x,z);
        for (int k=0;k<(x+1)*(z+1);++k) {
            auto value=uint16_t(rng.Next());
            if ((i/16)%5==0) value=128;
            if ((i/16)%5==1) value=uint16_t(value%2048);
            m.Data()[k]=value;
        }
        m.UpdateRanges({0,0,x,z});
        Vector3 p{(scalar()+1.f)*.5f*x,scalar()*260+256,(scalar()+1.f)*.5f*z};
        Vector3 d{scalar()*x,scalar()*512,scalar()*z};
        float t0=0,t1=2;
        switch (i%24) {
        case 0: d={0,-1,0}; t1=1024; break;
        case 1: d={0,1,0}; t1=1024; break;
        case 2: p={float(x),1,float(z)}; d={-1,-1,-1}; break;
        case 3: p={0,1,0}; d={1,-1,1}; break;
        case 4: d.x=d.z; d.y=-1; break;
        case 5: d.x=0; break;
        case 6: d.z=-0.f; break;
        case 7: d.y=0; break;
        case 8: d={}; break;
        case 9: p.y=700; d.y=-1024; break;
        case 10: p.x=-1; d.x=0; break;
        case 11: p.z=float(z)+1; d.z=0; break;
        case 12: p.x=float(x)+1; d.x=-float(x); break;
        case 13: p.y=-4; break;
        case 14: p={.25f,4,.75f}; d={1,-3,-1}; break;
        case 15: t0=t1=0; break;
        case 16: t0=1; t1=-1; break;
        case 17: t0=-2; break;
        case 18: d={1.f/65536.f,-1,-1.f/65536.f}; t1=1024; break;
        case 19: p.y=1; d.y=-1; break;
        case 20: case 21: case 22: case 23:
            p=Vector3{rng.Value()*.002f*x,rng.Value()*.7f+300,rng.Value()*.002f*z};
            d=Vector3{rng.Value()*.003f*x,rng.Value(),rng.Value()*.003f*z};
            t0=rng.Value()*.001f;
            t1=t0+std::fabs(rng.Value())*.01f;
            break;
        default: break;
        }
        auto a=vector(),b=vector();
        if (!(i%8)) b=a;
        test(m,Ray{p,d,t0,t1},a,b);
        std::putchar('\n');
    }
    return 0;
}
} // namespace heighttrace
