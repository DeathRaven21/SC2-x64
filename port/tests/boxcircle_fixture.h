#pragma once
#include "primitive_fixture.h"
#include <initializer_list>

namespace primitives {

template<class Box,class Circle,class Pt,class Test>
int Planar(int argc,char** argv,Test test) {
    const unsigned count=argc>1 ? std::atoi(argv[1]) : 512;
    floats::Random rng{0xdaa110};
    auto scalar=[&] { return float(int(rng.Next()%8193)-4096)/901.f; };
    auto vec=[&] { return Pt{scalar(),scalar()}; };
    const Box unit{{},{{1,0},{0,1}},{1,1}};
    for (unsigned i=0;i<count;++i) {
        const float v=scalar(),r=1.f/(1+v*v);
        const float s=2*v*r,c=(1-v*v)*r;
        Box b{vec(),{{c,s},{-s,c}},{std::fabs(scalar()),std::fabs(scalar())}};
        Circle circle{vec(),std::fabs(scalar())};
        Pt v0=vec(),v1=vec();
        switch (i%23) {
            case 0: b=unit; circle={{5,4},5}; break;
            case 1: b=unit; circle={{5,4},std::nextafter(5.f,0.f)}; break;
            case 2: b=unit; circle={{1,1},0}; break;
            case 3: b=unit; circle={{2,0},1}; v0={-1,0}; v1={}; break;
            case 4: b=unit; circle={{6,2},0}; v0={-7,-2}; v1={}; break;
            case 5: b.extent[0]=0; circle.radius=0; break;
            case 6: b=unit; v0=v1; break;
            case 7: b.axis[0].x*=2; break;
            case 8: circle.center=b.center; break;
            case 9: b=unit; circle={{-3,-3},1}; v0={2,2}; v1={}; break;
            case 10: b=unit; circle={{-2,-3},1}; v0={0,3}; v1={}; break;
            case 11: b=unit; circle={{1,3},1}; v0={0,-1}; v1={}; break;
            case 12: b=unit; circle={{-3,-5},.125f}; v0={1,3}; v1={}; break;
            case 13: b=unit; circle={{-2,1},0}; v0={1,0}; v1={}; break;
            case 14: b=unit; circle={{-4,0},1}; v0={1,1}; v1={}; break;
        }
        test(b,circle,v0,v1,scalar(),i);
        std::putchar('\n');
    }
    return 0;
}

} // namespace primitives
