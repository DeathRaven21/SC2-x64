#pragma once
#include "float_fixture.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace camera_case {
using gpg::Vector3;
using gpg::Matrix4;
using U=unsigned;
using floats::Bits;
using floats::Print;

struct Object { Vector3 center,axis[3],extent; float radius; };
struct Sample {
    Vector3 eye,target,sun;
    float depth,distance,maximum;
    unsigned fidelity;
    bool clip,hardware,stencil,overrideDepth;
    float span,fit;
    std::vector<Object> items;
    explicit Sample(unsigned i) {
        floats::Random rng{0xb39a527u+i*7};
        auto value=[&] { return (int(rng.Next()%1024)-512)*.001953125f; };
        auto coord=[&] { return 400.f+150.f*value(); };
        depth=8+value()*7;
        distance=280.f+value()*220;
        maximum=700;
        fidelity=1+((i/3)%4);
        clip=bool(i&1);
        hardware=bool(i&2);
        stencil=bool(i&4);
        fit=i%3 ? 88.f : 73.f;
        overrideDepth=i%5==0 || i%13==0;
        span=i%13==0 ? (i&1?0.f:-8.f) : 96.f;
        target={coord(),8,coord()};
        eye={target.x+value()*42,distance,target.z+value()*80};
        sun={value()*.85f,1,value()*.85f};
        if (i%4==0) sun=eye-target;
        unsigned count=i%17 ? 1+rng.Next()%31 : 0;
        for (unsigned j=0;j<count;++j) {
            float radius=4+value()*3;
            Vector3 center=j?Vector3{coord(),value()*200,coord()}:target;
            items.push_back({center,{{1,0,0},{0,1,0},{0,0,1}},
                             {radius*.5f,radius*.6f,radius*.5f},radius});
        }
    }
};

template<class Camera> void Configure(Camera& camera,const Sample& test) {
    Matrix4 projection={{{1.25f,0,0,0},{0,2.f,0,0},{0,0,-1.001f,-1},{0,0,-2.f,0}}};
    camera.SetProjection(projection);
    camera.SetLookAt(test.eye,test.target,{0,1,0});
}

template<class Host> int Exercise(int count) {
    Host host;
    for (int i=0;i<count;++i) {
        std::printf("%d ",i);
        host.Apply(Sample(i));
        std::puts("");
    }
    return 0;
}
}
