#pragma once
#include "geometree_fixture.h"
#include <cmath>

namespace lines {
using namespace gpg;
using geo::Append;
struct Vertex { Vector3 p; std::uint32_t extra[2]; };

struct Case {
    Vector3 origin,direction,inverse,normal,sides;
    AxisAlignedBox box;
    Vector3 center,extent;
    Vector3 axis[3]{{1,0,0},{0,1,0},{0,0,1}};
    Triangle tri;
    Vertex vertices[7]{};
    unsigned indices[7]{~0u,0,1,2,3,4,5};
    geo::Bytes bytes;

    void Record(AxisAlignedBox bounds,unsigned first,unsigned count,bool leaf) {
        Append(bytes,bounds);
        Append(bytes,std::uint8_t(!leaf));
        Append(bytes,std::uint8_t(leaf));
        Append(bytes,0u);
        Append(bytes,6u);
        Append(bytes,first);
        Append(bytes,count);
        Append(bytes,std::uint8_t(!leaf));
        Append(bytes,std::uint8_t(!leaf));
    }
};
inline void Result(bool hit,float distance) {
    std::printf("%d %08x ",hit,floats::Bits(distance));
}
void Test(const Case& c);
inline int Run(int argc,char** argv) {
    int count=argc>1 ? std::atoi(argv[1]) : 16384;
    floats::Random r{0x494e60};
    auto point=[&]() { return Vector3{r.Value(),r.Value(),r.Value()}; };
    for (int i=0;i<count;++i) {
        Case c{};
        c.origin=point();
        c.direction=point();
        auto& t=c.tri;
        t={point(),point(),point()};
        auto size=point();
        c.sides={std::fabs(size.x),std::fabs(size.y),std::fabs(size.z)};
        c.box={c.sides*(-1.f),c.sides};
        switch (i%24) {
        case 0: c.direction={}; break;
        case 1: c.origin=t.a; break;
        case 2: c.direction=t.a-c.origin; break;
        case 3: t.c=t.a; break;
        case 4: c.origin=c.box.low; c.direction={0,-0.f,1}; break;
        case 5: c.origin=c.box.high; c.direction={0,-1,-0.f}; break;
        case 6: c.origin={}; c.direction={1.e6f,1.e7f,-1.e6f}; break;
        case 7: c.origin=t.b; c.direction=t.c-t.b; break;
        case 8: t.a.z=t.b.z=t.c.z=c.origin.z=c.direction.z=0; break;
        case 9: t.a.x=t.b.x=t.c.x=c.origin.x=c.direction.x=0; break;
        case 10: t.a.y=t.b.y=t.c.y=c.origin.y=c.direction.y=0; break;
        case 11: t={{},{1,0,0},{0,1,0}}; c.origin={.25f,.25f,1}; c.direction={0,0,1.e-6f}; break;
        case 12: t={{},{1,0,0},{0,1,0}}; c.origin={.25f,.25f,1}; c.direction={0,0,-1.e-6f}; break;
        case 13: t.a.x=t.b.x=t.c.x=c.box.high.x; break;
        case 14: t.a.y=t.b.y=t.c.y=c.box.low.y; break;
        case 15: t.a=c.box.high; break;
        case 16: t.b=c.box.low; break;
        case 17: t.c=c.box.high; break;
        case 18: c.box={t.a,t.a}; break;
        case 19: c.box={t.b,t.b}; break;
        case 20: c.box={t.c,t.c}; break;
        case 21: c.direction=t.a; c.origin={}; c.box.low=t.a; break;
        case 22: c.direction={1,0,0}; c.origin={-10,0,0}; t={{1,1,0},{2,-1,0},{-1,-1,0}}; break;
        default: break;
        }
        auto u=t.b-t.a,v=t.c-t.a;
        c.normal={u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
        c.inverse={1.f/c.direction.x,1.f/c.direction.y,1.f/c.direction.z};
        c.center=point();
        c.extent=c.sides;
        if (i%5==0) {
            c.axis[0]={0,-1,0};
            c.axis[1]={1,0,0};
        } else if (i%5==1) {
            c.axis[0]={.8f,0,-.6f};
            c.axis[2]={.6f,0,.8f};
        } else if (i%5==2) {
            for (auto& axis:c.axis) axis=point()*.001f;
        } else if (i%5==3) {
            c.center=c.box.high+c.extent;
        } else {
            c.center=t.a;
            c.extent={};
        }
        c.vertices[1].p=t.a;
        c.vertices[2].p=t.b;
        c.vertices[3].p=t.c;
        for (int k=4;k<=6;++k) c.vertices[k].p=point();
        constexpr AxisAlignedBox root{{-1000,-1000,-1000},{1000,1000,1000}};
        // Build one branch long enough to spill the traversal's 50 inline entries.
        int depth=i%1024==0 ? 54 : 1;
        for (int k=0;k<depth;++k) c.Record(root,0,2,false);
        c.Record(c.box,0,1,true);
        for (int k=0;k<depth;++k) c.Record(root,3,1,true);
        Test(c);
    }
    return 0;
}
} // namespace lines
