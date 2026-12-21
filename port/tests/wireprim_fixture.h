#pragma once
#include "float_fixture.h"
namespace shapes {
struct Case {
    Vec origin,x,y,z,extent;
    float q[4],r;
    Matrix matrix;
    U color;
    Vertex vertices[23];
    Index indices[23];
};
template<class T>
void Storage(T* first,T* end,T* limit,bool heap) {
    std::printf("%td.%td.%d ",end-first,limit-first,heap);
    if constexpr (sizeof(T)==2) {
        while (first!=end) std::printf("%04x",unsigned(*first++));
    } else {
        while (first!=end) floats::Print(*first++);
    }
    std::puts("");
}

void Test(Session&,const Case&);

inline int Run(int argc,char** argv) {
    const int count=argc>1 ? std::atoi(argv[1]) : 384;
    floats::Random r{0x459af0};
    auto vec=[&]() { return Vec{r.Value(),r.Value(),r.Value()}; };
    Session session;
    for (int i=0;i<count;++i) {
        Case t{};
        t.origin=vec();
        t.x=vec();
        t.y=vec();
        t.z=vec();
        if (i%7==0) t.z={0,0,-1};
        if (i%7==1) t.z={};
        t.extent=vec();
        for (float& c:t.q) c=r.Value()*.001f;
        t.r=r.Value();
        for (auto& row:t.matrix.row) for (float& v:row) v=r.Value();
        t.color=r.Next();
        for (auto& v:t.vertices) v=Vertex{vec(),r.Next(),{r.Value(),r.Value()}};
        for (auto& n:t.indices) n=Index(r.Next());
        session.SetUV(t.q[0],t.q[1],t.q[2],t.q[3]);
        Test(session,t);
        session.Flush();
    }
    return 0;
}
} // namespace shapes
