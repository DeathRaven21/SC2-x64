#pragma once
#include "../include/gpg/Collision.h"
#include "../include/gpg/Rect.h"
#include "prim_batch_fixture.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace resicons {
using U=std::uint32_t;
using floats::Bits;
using floats::Print;
constexpr int edge=129;
struct Field {
    std::uint16_t heights[edge*edge];
    Field() {
        for (int y=0;y<edge;++y) for (int x=0;x<edge;++x)
            heights[y*edge+x]=std::uint16_t((x*373+y*193+12*x*y)%3125);
    }
};
struct Sample {
    bool enabled,fullCoverage;
    U time,mask,width[2],height[2];
    float distance,scale;
    float w,h;
    gpg::Vector4 lod;
    gpg::Matrix4 vp;
    gpg::Plane planes[6];
    gpg::Rect2i playable;
    unsigned count;
    struct Deposit { int type; gpg::Rect2i bounds; } items[160];
    bool Load(const char* name,U border,U& x,U& y) const {
        std::printf("%s ",name);
        Print(border);
        U index=!std::strcmp(name,"/textures/splats/mass_strategic.dds")?0:1;
        x=width[index];
        y=height[index];
        return (mask&(1u<<index))!=0;
    }
};

template<class Test> int Run(int argc,char** argv,Test test) {
    int n=argc>1?std::atoi(argv[1]):512;
    Field f;
    for (int j=0;j<n;++j) {
        U i=U(j);
        Sample s{};
        s.enabled=j%11!=3;
        s.fullCoverage=j==0;
        s.time=i*53+71;
        s.mask=i%6<3?3:i%4;
        s.width[0]=21+i%38;s.width[1]=34+i%44;
        s.height[0]=24+i%32;s.height[1]=27+i%42;
        s.w=673.25f+float(i%61);
        s.h=451.5f+float(i%117);
        s.distance=i%3==0?75.f:float(i%201);
        s.scale=(float(i%19)+2)/8;
        s.lod=i%5==1?gpg::Vector4{.6f,.9f,-.1f,42.f}:gpg::Vector4{0,0,0,i%5==0?75.f:152.f};
        // The first frame fills both inline buffers and forces both growth paths.
        if (s.fullCoverage) s.lod.w=152;
        s.vp={{{.0171f,0,0,0},{0,.0017f,.1f,0},{0,.0183f,0,i%2?.001f:0},
               {-.93f,-.85f,0,1}}};
        int margin=int(i%4)*6;
        s.playable={margin,margin,128-margin,128-margin};
        s.planes[0]={{-1,0,0},-(i%3==0?0.f:13.f)};
        s.planes[1]={{1,0,0},128};
        s.planes[2]={{0,0,-1},0};
        s.planes[3]={{0,0,1},i%3==0?128.f:94.f};
        s.planes[4]={{0,-1,0},0};
        s.planes[5]={{0,1,0},64};
        s.count=i%8==0?160:i%23;
        for (U k=0;k<s.count;++k) {
            int x=int((i*7+k*19)%123),z=int((i*11+k*43)%123);
            int size=1+int(k%5);
            s.items[k]={k%3==0?2:1,{x,z,x+size,z+size}};
        }
        Print(i);
        test(f,s);
        std::puts("");
    }
    return 0;
}
} // namespace resicons
