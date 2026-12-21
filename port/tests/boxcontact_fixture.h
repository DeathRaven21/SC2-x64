#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <cmath>

namespace contact {
using gpg::Vector3;
using floats::Print;

template<class Box,class Test>
int Run(int argc,char** argv,Test test) {
    unsigned count=argc>1 ? std::atoi(argv[1]) : 8192;
    floats::Random rng{0x49c910};
    auto random=[&] { return float(int(rng.Next()%2049)-1024)/1024.f; };
    auto vector=[&] { return Vector3{random(),random(),random()}; };
    auto rotated=[&] {
        auto axis=vector();
        auto rot=vector();
        Vector3 other{axis.y*rot.z-axis.z*rot.y,axis.z*rot.x-axis.x*rot.z,
                      axis.x*rot.y-axis.y*rot.x};
        if (other.Dot(other)<1.e-5f) { axis={1,0,0};other={0,1,0}; }
        axis*=1.f/std::sqrt(axis.Dot(axis));
        other*=1.f/std::sqrt(other.Dot(other));
        Vector3 third{axis.y*other.z-axis.z*other.y,axis.z*other.x-axis.x*other.z,
                      axis.x*other.y-axis.y*other.x};
        return Box{vector(),{axis,other,third},vector()+Vector3{1,1,1}};
    };
    const Box unit{{},{ {1,0,0},{0,1,0},{0,0,1} },{1,1,1}};
    for (unsigned i=0;i<count;++i) {
        Box a=rotated(),b=rotated();
        Vector3 d=vector();
        switch(i%20) {
        case 0: a=b=unit; b.center={2,0,0}; break;
        case 1: a=b=unit; b.center={0,2.0000002f,0}; break;
        case 2: a=b=unit; b.center={0,0,-1}; d={.001f,.001f,.001f}; break;
        case 3: a=b=unit; d={-.001f,-.001f,-.001f}; break;
        case 4: b=a; b.center=a.center+a.axis[1]; break;
        case 5: a.extent={}; b.center=a.center; break;
        case 6: a=b={}; break;
        case 7: b.center=b.center*10; break;
        case 8: a.center={-0.f,+0.f,-0.f}; d=a.center; break;
        case 9: a.axis[2]=b.axis[0]; break;
        case 10: b.extent.y=-0.f; a.extent.x=-a.extent.x; break;
        case 11: a.axis[0]*=.000999f; break;
        case 12: a.center.z=floats::FromBits(0xff801234u); break;
        case 13: b.center=a.center; break;
        case 14: a.axis[2]=vector(); b.axis[1]=vector(); break;
        default: break;
        }
        test(a,b,d);
        std::putchar('\n');
    }
    return 0;
}
} // namespace contact
