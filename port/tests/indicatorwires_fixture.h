#pragma once
#include "spatialtree_fixture.h"
#include "userbounds_fixture.h"
#include "../include/gpg/Collision.h"

namespace debugwire {
using U=unsigned;
using tree::Check;
using floats::Bits;

struct Box { gpg::Vector3 center,axis[3],extent; };
struct Actor { Box box;float radius; };
struct Test {
    U flags;
    const picking::Sample& unit;
    gpg::Matrix4 view,projection;
    gpg::Vector4 pixel;
    gpg::Plane planes[6]{{{1,0,0},108},{{-1,0,0},0},{{0,1,0},56},
                          {{0,-1,0},12},{{0,0,1},84},{{0,0,-1},0}};
    Actor actors[32];
    gpg::AxisAlignedBox bounds[32];
    U modelCount,planeCount;
    bool occupied;
    Test(U n,const picking::Sample& t) : flags(n&31),unit(t) {
        tree::Sequence random{n+873};
        for (auto matrix:{&view,&projection})
            for (auto& row:matrix->row) for (float& v:row) v=random.Key();
        pixel={random.Key(),random.Key(),random.Key(),random.Key()};
        modelCount=n%33;
        planeCount=(n/5)%7;
        occupied=n%7==2;
        for (U i=0;i<modelCount;++i) {
            auto b=random.Bounds(128,128);
            auto& box=bounds[i];
            box={{b.low.x,b.low.y,b.low.z},{b.high.x,b.high.y,b.high.z}};
            actors[i]={{(box.low+box.high)*.5f,{{1,0,0},{0,0,-1},{0,1,0}},
                        (box.high-box.low)*.5f},float(i)+.25f};
        }
    }
};
struct Capture {
    tree::Digest hash;
    U boxes=0,spheres=0,flushes=0;
    void Select(const char* name) {
        Check(!std::strcmp(name,"TAlphaBlendLinearSample"));
        hash.Add(1);
    }
    void Solid(U color) { Check(color==~0u);hash.Add(color); }
    void Box(const void* box,U color) { ++boxes;hash.Add(color);hash.Data(box,15); }
    void Sphere(gpg::Vector3 center,float radius) {
        ++spheres;
        hash.Add(Bits(radius));hash.Data(&center,3);
    }
    void Flush(const void* view,const void* projection) {
        ++flushes;
        hash.Data(view,16);hash.Data(projection,16);
    }
};
inline Capture output;
template<class Host> int Run(int argc,char** argv) {
    U index=0;
    return picking::Run(argc,argv,[&](const picking::Sample& t) {
        Test test(index++,t);
        output={};
        Host host(test);
        host.Draw(test);
        std::printf("%u %u %u %u %08x",index,output.flushes,output.boxes,output.spheres,output.hash.word);
    });
}
} // namespace debugwire
