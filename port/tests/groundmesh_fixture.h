#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <array>
#include <vector>

namespace groundmesh {
using U=unsigned;
using gpg::Vector3;
inline U trial;
inline void Check(bool ok) {
    if (!ok) { std::fprintf(stderr,"groundmesh sample %u\n",trial); std::abort(); }
}
struct Vertex { Vector3 p; U uv[2],n,t,b; };
static_assert(sizeof(Vertex)==32);
struct Sample {
    using TriangleList=std::vector<U>;
    std::vector<Vertex> vertices;
    TriangleList indices;
    Vector3 position,size,rotation;
    U expires=0,order=0;
    bool diffuse,normal;
    Sample() {
        floats::Random rng{0x9d0150+trial*41};
        auto pack=[](int x,int y,int z) { return U(x&1023)|(U(y&1023)<<10)|(U(z&1023)<<20); };
        for (int z=-1;z<=1;++z) for (int x=-1;x<=1;++x) {
            int tilt=trial%5 ? int(rng.Next()%49)-24 : 0;
            vertices.push_back({{float(x*3),tilt/64.f,float(z*3)},{},
                   pack(tilt,511,-tilt),pack(511,-tilt,0),pack(0,tilt,511)});
        }
        for (U a:{0,1,3,4}) indices.insert(indices.end(),{a,a+3,a+1,a+1,a+3,a+4});
        float x=trial%29==9 ? 20 : (int(rng.Next()%16)-12)*.25f;
        position={x,(int(rng.Next()%9)-4)/16.f,-1};
        size={1+(rng.Next()%68)/16.f,1+(rng.Next()%30)/8.f,1+(rng.Next()%65)/16.f};
        auto angle=[&] {return (int(rng.Next()%31)-15)/64.f;};
        rotation={trial%4 ? angle() : 0,trial%5 ? 11*angle() : 0,trial%6 ? angle() : 0};
        expires=trial%11 ? (rng.Next()>>2) : 0;
        order=rng.Next();
        diffuse=trial%3!=1;
        normal=trial%3!=0;
    }
};
inline void Show(const void* data,U bytes) {
    for (U i=0;i<bytes;++i) std::printf("%02x",static_cast<const unsigned char*>(data)[i]);
    std::printf(" ");
}

template<class F> int Run(int argc,char** argv,F test) {
    U n=argc>1 ? U(std::atoi(argv[1])) : 1024;
    for (trial=0;trial<n;++trial) {
        Sample s;
        std::printf("%u ",trial);
        test(s);
        std::puts("");
    }
    return 0;
}
} // namespace groundmesh
