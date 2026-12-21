#pragma once
#include "float_fixture.h"
#include "../include/gpg/Collision.h"
#include <cmath>
#include <utility>

namespace drawcull {
using U=uint32_t;
using floats::Print;
using gpg::Vector3;

struct Input {
    gpg::Plane planes[40];
    U count,mask;
    gpg::AxisAlignedBox box;
    gpg::Sphere sphere;
    Vector3 motion,origin,direction;
    float minimum,maximum;
    Vector3 center,axis[3],extent;
};
void Test(const Input&);

static int Run(int argc,char** argv) {
    U count=argc>1 ? std::atoi(argv[1]) : 4096;
    floats::Random random{0x49a820};
    auto scalar=[&] { return random.Value()*.005f; };
    auto vector=[&] { return Vector3{scalar(),scalar(),scalar()}; };
    for (U i=0;i<count;++i) {
        Input t{};
        t.count=6;
        t.mask=random.Next();
        t.box={vector(),vector()};
        t.sphere={vector(),std::fabs(scalar())};
        t.motion=vector();
        t.origin=vector();
        t.direction=vector();
        t.minimum=-1;
        t.maximum=5;
        t.center=vector();
        t.extent=vector();
        for (int j=0;j<3;++j) {
            t.axis[j][j]=1.f;
            t.extent[j]=std::fabs(t.extent[j]);
            if (t.box.high[j]<t.box.low[j]) std::swap(t.box.low[j],t.box.high[j]);
            t.planes[j*2].normal[j]=1.f;
            t.planes[j*2+1].normal[j]=-1.f;
            t.planes[j*2].distance=t.planes[j*2+1].distance=1.f;
        }
        if (i&32) {
            t.count=1+random.Next()%40;
            for (U k=0;k<t.count;++k) t.planes[k]={vector(),scalar()};
            for (auto& axis:t.axis) axis=vector();
        }
        switch (i%24) {
        case 0: t.count=0; break;
        case 1: t.direction={1,0,0}; break;
        case 2: t.direction={0,0,0}; break;
        case 3: t.origin={}; t.direction={-1,0,1}; break;
        case 4: t.origin={1,0,0}; t.direction={-1,0,0}; break;
        case 5: t.origin={1,0,0}; t.direction={1,0,0}; break;
        case 6: t.box={{1,0,0},{2,0,0}}; break;
        case 7: t.box={{-1,-1,-1},{1,1,1}}; break;
        case 8: t.sphere={{2,0,0},1}; t.motion={}; break;
        case 9: t.sphere={{-2,0,0},1}; t.motion={3,0,0}; break;
        case 10: t.direction={1.e-7f,1.e-6f,-1.e-6f}; break;
        case 11: t.direction={1.e-40f,-1.e-40f,0.f}; break;
        case 12: t.direction={-0.f,-0.f,-0.f}; break;
        case 13: t.minimum=5; t.maximum=1; break;
        case 14: t.sphere.radius=-1; break;
        case 15: t.origin={}; t.direction={0,-1,0}; break;
        case 16: t.mask=0; break;
        case 17: t.mask=~0u; break;
        case 18: t.count=1; t.planes[0]={{1,-0.f,0.f},0}; t.box={{-0.f,1,2},{0.f,3,4}}; break;
        case 19: t.origin={0,2,0}; t.direction={0,1,0}; break;
        case 20: t.sphere.radius=floats::FromBits(0x7fc00000); break;
        case 21: t.box.high.z=floats::FromBits(0x7fc00000); break;
        case 22: t.center={-0.f,0.f,-0.f}; break;
        default: break;
        }
        Test(t);
        std::puts("");
    }
    return 0;
}
} // namespace drawcull
