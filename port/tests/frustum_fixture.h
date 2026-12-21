#pragma once
#include "float_fixture.h"
#include "../include/gpg/Collision.h"

namespace planes {
using floats::Print;
struct Case {
    gpg::Segment segment;
    gpg::Matrix4 matrix;
    float q[4];
    gpg::Vector4 vector;
    gpg::Plane planes[16];
    gpg::Vector4 equations[16];
    unsigned count;
};

template<class Storage>
void Trace(const Storage& v) {
    unsigned n=unsigned(v.size());
    std::printf("%u/%u/%d ",n,unsigned(v.capacity()),v.mStart==v.mOriginal);
    for (unsigned i=0;i<n;++i) Print(v[i]);
}

template<class Frustum>
void Dump(const Frustum& f) {
    Trace(f.planes);
    Trace(f.equations);
    Trace(f.negative);
    Trace(f.positive);
    std::puts("");
}

template<class Storage,class T>
void Vector(Storage& v,const T* src) {
    v.InsertRange(v.mStart,src,src+3);
    v.InsertRange(v.mStart+1,src+3,src+4);
    v.InsertRange(v.mStart+3,src+4,src+6);
    v.reserve(5);
    Trace(v);
    v.InsertRange(v.mStart+5,src+6,src+8);
    Trace(v);
    v.reserve(13);
    v.resize(12,src[10]);
    Trace(v);
    v.resize(2,src[10]);
    Trace(v);
    std::puts("");
}

template<class Frustum>
void Exercise(const Case& t) {
    Frustum f;
    Dump(f);
    Vector(f.planes,t.planes);
    Vector(f.equations,t.equations);
    f.planes.InsertRange(f.planes.mStart+1,t.planes,t.planes+t.count);
    f.Rebuild();
    Dump(f);
    Frustum copy(f);
    f.Reset();
    Dump(copy);
    Dump(f);
    f=copy;
    const auto& alias=f;
    f=alias;
    f.planes.resize(t.count,t.planes[0]);
    f.Rebuild();
    copy=f;
    Dump(copy);
    f.Reset();
    f.Reset();
    Dump(f);
}

void Test(const Case& t);
inline int Run(int argc,char** argv) {
    const int count=argc>1 ? std::atoi(argv[1]) : 512;
    floats::Random r{0x49a700};
    auto vec=[&]() { return gpg::Vector3{r.Value(),r.Value(),r.Value()}; };
    for (int i=0;i<count;++i) {
        Case t{};
        t.segment={vec(),vec()};
        for (auto& row:t.matrix.row)
            for (auto& x:row) x=r.Value();
        for (auto& x:t.q) x=r.Value()*.001f;
        for (int j=0;j<16;++j) {
            auto n=vec();
            t.planes[j]={n,r.Value()};
            t.equations[j]={n.x,n.y,n.z,-t.planes[j].distance};
        }
        t.planes[0]={{-0.f,0,-0.f},-0.f};
        t.vector=t.equations[0];
        t.count=r.Next()%17;
        switch (i%12) {
        case 0: t.segment.b=t.segment.a; break;
        case 1: t.segment={{},{1.e-6f,0,0}}; break;
        case 2: t.segment={{},{1.0000001e-6f,0,0}}; break;
        case 3: t.matrix={}; break;
        case 4: t.vector={0,-0.f,0,1}; break;
        case 5: t.q[0]=floats::FromBits(0x7f800004u); break;
        case 6: t.vector.x=floats::FromBits(0xff800123u); break;
        case 7: t.vector={-0.f,0,0,0}; break;
        case 8: t.segment.a={-0.f,0,-0.f}; break;
        case 9: t.vector={r.Finite(),r.Finite(),r.Finite(),r.Finite()}; break;
        default: break;
        }
        Test(t);
    }
    return 0;
}
} // namespace planes
