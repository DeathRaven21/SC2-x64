#pragma once
#include "float_fixture.h"
#include <cmath>
#include "../include/gpg/Geometry.h"

namespace bounds {
using U=uint32_t;
using floats::Print;
using gpg::Vector3;
struct Input {
    gpg::AxisAlignedBox box;
    gpg::Sphere sphere;
    float rotation[4];
    Vector3 position;
    int mask[3];
    float base,exponent;
};

void Test(const Input& t);

inline int Run(int argc,char** argv) {
    unsigned count=argc>1 ? std::atoi(argv[1]) : 4096;
    floats::Random random{0x4993a0};
    auto v=[&] { return Vector3{random.Value(),random.Value(),random.Value()}; };
    for (U i=0;i<count;++i) {
        auto a=v(),b=v();
        Input t{{a,b},{v(),random.Value()},{},v(),{},0,0};
        t.base=std::fabs(random.Value())*.03f+.01f;
        t.exponent=random.Value()*.02f;
        for (auto& value:t.rotation) value=random.Value()*.001f;
        for (int& value:t.mask) value=int(random.Next());
        switch (i%16) {
        case 0: t.box={{0,0,0},{4,4,4}}; t.sphere={{-1,2,2},1}; break;
        case 1: t.box={{0,0,0},{4,4,4}}; t.sphere={{-1,2,2},.99999994f}; break;
        case 2: t.box={{-1,-1,-1},{1,1,1}}; t.sphere={{},0}; t.mask[2]=0; break;
        case 3: t.sphere={a,-0.f}; t.box={a,a}; t.mask[1]=0; break;
        case 4: t.sphere.center.x=floats::FromBits(0x7fc01000); break;
        case 5: t.rotation[0]=1; t.rotation[1]=t.rotation[2]=t.rotation[3]=0; break;
        case 6: t.rotation[0]=-0.f; t.rotation[2]=0.f; t.mask[0]=0; break;
        case 7: t.base=-t.base; t.exponent=float(int(i%17)-8); break;
        case 8: t.base=0.f; t.exponent=1.f; break;
        case 9: t.box.low.x=random.Finite(); t.box.high.z=random.Finite(); break;
        case 10: t.sphere.radius=floats::FromBits(0x7f800001u); break;
        case 11: t.position={-0.f,+0.f,-0.f}; break;
        default: break;
        }
        Test(t);
        std::puts("");
    }
    return 0;
}
} // namespace bounds
