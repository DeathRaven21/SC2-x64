#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <array>
#include <cstdlib>

namespace lifebars {
using U=std::uint32_t;
using floats::Print;
struct Sample {
    bool unit=false;
    int tick=0;
    float fraction=0;
    float health=0,maximum=0;
    std::array<float,4> gauges{};
    float width=0,height=0,offset=0;
    gpg::Vector3 position{};
    gpg::Vector4 pixel{};
    float viewport[2]{};
    float projection[16]{},view[16]{};
};

template<class Vertex,class Index>
void Result(float x,float y,U topology,const Vertex* vertices,U nv,const Index* indices,U ni) {
    Print(x);Print(y);Print(topology);Print(nv);Print(ni);
    for (U i=0;i<nv;++i) Print(vertices[i]);
    for (U i=0;i<ni;i+=2) Print(U(indices[i])|(U(indices[i+1])<<16));
}
template<class Check> int Run(int argc,char** argv,Check check) {
    floats::Random rng{0xbc7ace5};
    auto val=[&] { return rng.Value()*.001f; };
    int n=argc>1 ? std::atoi(argv[1]) : 1024;
    for (int i=0;i<n;++i) {
        Sample t;
        t.unit=i%11!=0;
        t.tick=i%67;
        t.fraction=i%3 ? (i%11)*.1f : 0;
        const float hp[]={.25f,.75f,0,.5f,.251f,.751f,1,1.2f,-.01f,.01f};
        t.health=hp[i%10]*128;
        t.maximum=i%37==3 ? 0 : 128;
        const float values[]={-1,0,.05f,.88f,1,2,-.5f,-1,0};
        t.gauges[0]=values[i%9];
        t.gauges[1]=values[(i/3)%9]*10;
        t.gauges[2]=i%7==1 ? 0 : i%7==4 ? 1e-7f : 10;
        t.gauges[3]=values[(i/7)%9];
        t.width=i%3 ? 1.7f+val() : -1;
        t.height=i%7 ? .05f+val()*.06f : 0;
        t.offset=i%5 ? val() : 0;
        t.viewport[0]=i%2 ? 1279.f : 640;
        t.viewport[1]=i%2 ? 721.f : 480;
        t.position={val(),val(),val()};
        t.pixel={.0001f*val(),.0002f*val(),.0002f*val(),i%3 ? .04f : .125f};
        for (int j=0;j<4;++j) t.projection[j*5]=t.view[j*5]=1;
        if (i%3) {
            t.projection[0]=.37f;
            t.projection[5]=-.61f;
            t.projection[11]=.25f;
            t.view[1]=-.11f;
            t.view[13]=val();
            t.view[14]=2;
        }
        if (i==0) {
            t.pixel={0,0,0,.125f};
            t.position={.1f,.23f,0};
        }
        Print(U(i));
        check(t);
        std::puts("");
    }
    return 0;
}
} // namespace lifebars
