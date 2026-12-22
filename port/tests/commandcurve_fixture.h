#pragma once
#include "float_fixture.h"
#include <climits>

namespace commandcurve {
using U=unsigned;
struct Trial {
    float p[4][3],width,start,repeat;
    float matrix[4][4],time;
    U color;
    int segments;
};
template<class V,class I>
void Show(U n,U m,const V* vertices,const I* indices) {
    std::printf("%u %u ",n,m);
    for (U i=0;i<n;++i) floats::Print(vertices[i]);
    for (U i=0;i<m;++i) std::printf("%04x",unsigned(indices[i]));
    std::puts("");
}
template<class Batch> int Run(int argc,char** argv) {
    floats::Random rng{0x18c41ab9};
    floats::Random derivative{0x98c714d3};
    U count=argc>1?std::atoi(argv[1]):1024;
    Batch batch;
    for (U i=0;i<count;++i) {
        Trial t{};
        for (auto& v:t.p) for (auto& x:v) x=rng.Value();
        t.color=rng.Next();
        t.width=(i%21)?rng.Value()*.02f:0.f;
        t.start=rng.Value();
        t.repeat=rng.Value()*.01f;
        static constexpr int counts[]{-20,0,1,2,3,5,7,10,19,20,22,32,58,INT_MAX};
        t.segments=counts[i%14];
        if (i%5==1) std::memset(t.p[2],0,2*sizeof t.p[2]);
        if (i%7==1) std::memcpy(t.p[0],t.p[1],sizeof t.p[0]);
        if (i%11==1) for (auto& p:t.p) for (auto& x:p) x*=1.e-9f;
        if (i%13==1) std::memset(t.p,0,sizeof t.p);
        if (i%17==1) t.repeat=-1.f;
        if (i%23==1) t.start=0.f;
        for (auto& row:t.matrix) for (float& v:row) v=derivative.Value();
        t.time=(i%9)?derivative.Value()*.01f:0;
        batch.SetUV(.125f,-.25f,.5f,1.f);
        batch.Draw(t);
    }
    return 0;
}
} // namespace commandcurve
