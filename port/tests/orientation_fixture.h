#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"

namespace orientation {
using V=gpg::Vector3;
using M=gpg::Matrix3;
using U=uint32_t;
using floats::Bits;
using floats::Print;

template<class Q>
struct Input { V from,to; Q q; float yaw,pitch,asin; };

template<class Q,class F>
int Run(int argc,char** argv,F test) {
    U n=argc>1?U(std::atoi(argv[1])):8192;
    floats::Random rng{0x541fd0};
    auto scalar=[&] { return float(int(rng.Next()%80001)-40000)/10000; };
    auto point=[&] { return V{scalar(),scalar(),scalar()}; };
    for (U i=0;i<n;++i) {
        Input<Q> t{point(),point(),{scalar(),scalar(),scalar(),scalar()},
                   scalar(),scalar(),float(int(rng.Next()%24001)-12000)/10000};
        switch (i%37) {
        case 0: t.from={}; t.to={}; t.q={}; t.yaw=t.pitch=t.asin=0; break;
        case 1: t.from={0,1,0}; t.to={0,-1,0}; t.q={1,0,0,0}; t.pitch=-0.f; t.asin=1; break;
        case 2: t.from={0,-1,0}; t.to={0,1,0}; t.q={1,0,0,0}; t.yaw=-0.f; t.asin=-1; break;
        case 3: t.from={1,0,0}; t.to={-1,0,0}; t.q={0,1,0,0}; t.pitch=0; break;
        case 4: t.from={0,0,1}; t.to={0,0,-1}; t.q={0,0,1,0}; t.yaw=0; break;
        case 5: t.from={1.e-6f,0,0}; t.to={1.e-7f,-1.e-7f,1.e-7f}; break;
        case 6: t.from={-.0001f,-1.e4f,0}; t.to={1,1,1}; t.q={0,0,0,1}; break;
        case 7: t.from={1,-1,1}; t.to={-1,1,-1}; t.yaw=t.pitch=-0.f; break;
        case 8: t.to=t.from*-1; break;
        case 9: t.to=t.from; t.q={0,0,-0.f,0}; break;
        case 10: t.from={1.e-20f,1.e-20f,0}; t.pitch=t.yaw=3.14159274f; break;
        case 11: t.from={0,1.e20f,0}; break;
        case 12: t.from={0,-0.f,-0.f}; t.to={1,-1,0}; break;
        case 13: t.asin=floats::FromBits(0x7fc00999); t.q.w=t.asin; break;
        case 14: t.pitch*=10000; t.yaw*=1.e10f; break;
        case 15: t.pitch=0; t.yaw=0; break;
        case 16: t.from={-1,-1,0}; t.to={1,1,0}; t.yaw=-0.f; t.pitch=0; break;
        case 17: t.from={0,1,-1}; t.to={0,-1,1}; t.yaw=0; t.pitch=-0.f; break;
        case 18: t.from={0,1.e-6f,0}; t.to={0,0,1}; break;
        case 19: t.yaw=floats::FromBits(1); t.pitch=floats::FromBits(0x80000001); break;
        case 20: t.pitch=floats::FromBits(0x7fc00011); break;
        case 21: t.from={0,floats::FromBits(0x7fc00029),0}; break;
        case 22: t.from={0,0,-1}; t.q={1,0,0,0}; t.to={0,-1,0}; break;
        case 23: t.pitch=1.57079637f; t.yaw=-3.14159274f; break;
        default: break;
        }
        test(t);
        std::putchar('\n');
    }
    return 0;
}
} // namespace orientation
