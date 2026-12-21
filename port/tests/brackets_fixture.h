#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <cstdlib>

namespace brackets {
using U=std::uint32_t;
using floats::Print;
using gpg::Vector3;
struct Pose { float w,x,y,z; Vector3 p; };
struct Sample {
    bool unit,circular;
    float turn,rate,fraction,highlight,fudge,lift,global,pixels,size,thickness;
    Vector3 dimensions,offset,scale;
    gpg::Vector4 pixel;
    gpg::AxisAlignedBox mesh;
    Pose current,previous;
    U color;
};
template<class Vertex,class Index>
void Result(U topology,const Vertex* vertices,U nv,const Index* indices,U ni,float fraction) {
    Print(fraction);Print(topology);Print(nv);Print(ni);
    for (U i=0;i<nv;++i) Print(vertices[i]);
    for (U i=0;i<ni;i+=2) Print(U(indices[i])|(U(indices[i+1])<<16));
}
template<class Check> int Run(int argc,char** argv,Check check) {
    floats::Random rng{0x741b03d};
    int n=argc>1 ? std::atoi(argv[1]) : 1024;
    auto val=[&] { return rng.Value()*.001f; };
    auto vec=[&] { return Vector3{val(),val(),val()}; };
    const Pose poses[]={{1,0,0,0,{}},{.8f,.6f,0,0,{}},{.8f,0,.6f,0,{}},
                        {.5f,-.5f,.5f,-.5f,{}},{.96f,0,0,.28f,{}}};
    for (int i=0;i<n;++i) {
        Sample t{};
        t.unit=i%7!=1;
        t.circular=i%4==2;
        t.turn=i%3 ? val() : 0;
        t.rate=i%4 ? 1 : .5f;
        t.fraction=(i%17)/16.f;
        t.highlight=i%3 ? 1 : 1.2f;
        t.fudge=1.85f+val()*.1f;
        t.lift=.12f+val()*.1f;
        t.global=.75f+val()*.1f;
        t.pixels=i%7 ? 3 : .5f;
        t.size=.2f+val()*.1f;
        const float values[]={0,.6f,.000009f,.00001f,.15f,-.125f};
        t.thickness=values[i%6];
        t.dimensions=vec()*4;
        if (!(i%3)) t.dimensions={1.5f,1,2};
        if (i%5) t.offset=vec();
        t.scale=Vector3{1,1,1}+vec();
        t.pixel={val()*.001f,val()*.001f,val()*.001f,.25f+val()*.04f};
        t.mesh={Vector3{-1,-1,-1}+vec(),Vector3{1,1,1}+vec()};
        t.current=poses[(i/3)%5];
        t.previous=poses[(i/7)%5];
        t.current.p=vec()*50;
        t.previous.p=t.current.p+vec()*2;
        t.color=rng.Next();
        Print(U(i));
        check(t);
        std::puts("");
    }
    return 0;
}
} // namespace brackets