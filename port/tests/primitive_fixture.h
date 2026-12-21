#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <cmath>

namespace primitives {
using gpg::Vector3;
using gpg::Sphere;
using floats::Bits;
using floats::Print;
inline void Check(bool ok) { if (!ok) std::abort(); }

template<class Box>
struct Sample {
    Box box,other;
    Sphere sphere;
    Vector3 start,end,velocity0,velocity1;
    float time;
};

template<class Box,class Test>
int Run(int argc,char** argv,Test test) {
    unsigned count=argc>1 ? std::atoi(argv[1]) : 512;
    floats::Random rng{0x52f810};
    auto scalar=[&] { return float(int(rng.Next()%4097)-2048)/1024; };
    auto vec=[&] { return Vector3{scalar(),scalar(),scalar()}; };
    auto rotated=[&] {
        const float v=scalar(),r=1.f/(1+v*v);
        const float s=2*v*r,c=(1-v*v)*r;
        Vector3 extent=vec()+Vector3{2,2,2};
        return Box{vec(),{{c,0,s},{0,1,0},{-s,0,c}},extent};
    };
    const Box unit{{},{{1,0,0},{0,1,0},{0,0,1}},{1,1,1}};
    for (unsigned i=0;i<count;++i) {
        Sample<Box> s{rotated(),rotated(),{vec(),scalar()+2},vec()*2,vec()*2,vec(),vec(),scalar()};
        if (i%5==0) {
            s.box=unit;
            s.sphere.radius=1;
            s.velocity0={};
            s.velocity1={};
        }
        switch (i%64) {
            case 0: s.sphere.center={}; s.start={}; s.end={}; break;
            case 1: s.box=unit; s.sphere={{2,0,0},1}; s.start={-3,0,0}; s.end={3,0,0}; break;
            case 2: s.box=unit; s.sphere={{1,1,1},0}; s.start={1,1,1}; s.end=s.start; break;
            case 3: s.box=unit; s.sphere={{2,2,0},1}; s.start={-2,1,0}; s.end={2,1,0}; break;
            case 4: s.box=unit; s.sphere={{2,2,2},2}; s.start={-2,-2,-2}; s.end={2,2,2}; break;
            case 5: s.sphere.center={1.0000001f,1,0}; s.start={-1,-0.f,1}; s.end={2,-0.f,1}; break;
            case 6: s.box.extent={}; s.sphere.center=s.box.center; break;
            case 7: s.box=unit; s.sphere.center={4,0,0}; s.velocity0={-4,0,0}; s.velocity1={}; break;
            case 8: s.box=unit; s.sphere.center={-4,4,0}; s.velocity0={4,-4,0}; s.velocity1={}; break;
            case 9: s.box=unit; s.sphere.center={4,4,-4}; s.velocity0={-4,-4,4}; s.velocity1={}; break;
            case 10: s.sphere.center={-3,0,0}; s.start={-1.000001f,1,1}; s.end={-1.f,1,1}; break;
            case 11: s.box.axis[0]*=2.f; s.box.axis[2].y=.5f; break;
            case 12: s.box=unit; s.sphere.center={3,0,3}; s.velocity0={-4,0,-2}; s.velocity1={}; break;
            case 13: s.sphere.radius=-.25f; s.box.extent.y=-1; break;
            case 14: s.box=s.other; s.end=s.start; break;
            case 15: s.start=s.sphere.center+Vector3{.5f,0,0}; s.end=s.start+Vector3{1.e-7f,0,0}; break;
            case 16: s.sphere.radius=0; s.end=s.sphere.center; break;
            case 17: s.box=unit; s.other=unit; s.other.center.x=2; break;
            case 18: s.box=unit; s.sphere.center={0,2,0}; s.velocity0={0,-1,0}; s.velocity1={}; break;
            case 19: s.box=unit; s.sphere.center={0,3,1}; s.velocity0={0,0,2}; s.velocity1={}; break;
            default: break;
        }
        test(s,i);
        std::putchar('\n');
    }
    return 0;
}
} // namespace primitives
