#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <string>

namespace debugdraw {
using U=uint32_t;
using Vec=gpg::Vector3;
struct Point { float x,y; };
struct Case {
    Vec origin,x,y,z,normal,extent;
    Point start,end,spacing;
    float r,angle,speed,gravity;
    float rotation[4];
    int columns,rows;
    U color,other,segments;
    uint16_t heights[16*16];
    int width,height;
};

template<class Iter>
void Dump(char tag,Iter begin,Iter end) {
    std::printf("%c ",tag);
    while (begin!=end) floats::Print(*begin++);
    std::puts("");
}
inline void AfterClear(unsigned lines,unsigned labels,unsigned world,unsigned screen,unsigned quads) {
    std::printf("c%u.%u.%u.%u.%u\n",lines,labels,world,screen,quads);
}

void Test(const Case&,int);

inline int Run(int argc,char** argv) {
    int count=argc>1 ? std::atoi(argv[1]) : 512;
    floats::Random r{0x455460};
    auto vector=[&]() { return Vec{r.Value()*.01f,r.Value()*.01f,r.Value()*.01f}; };
    for (int i=0;i<count;++i) {
        Case t{};
        t.origin=vector();
        t.x=vector();
        t.y=vector();
        t.z=vector();
        t.normal=vector();
        t.extent=vector();
        switch (i%8) {
        case 0: t.normal={0,0,-1}; break;
        case 1: t.normal={0,0,1}; break;
        case 2: t.normal={}; break;
        case 3: t.normal={1.e-7f,0,-1}; break;
        default: break;
        }
        t.width=1+int(r.Next()%16);
        t.height=1+int(r.Next()%16);
        for (auto& h:t.heights) h=uint16_t(r.Next());
        t.start={r.Value()*.008f,r.Value()*.008f};
        t.end={r.Value()*.018f,r.Value()*.018f};
        if (i%4==0) {
            t.start={-1.5f,-2.5f};
            t.end={float(t.width),float(t.height)};
        }
        t.spacing={.9f+(r.Next()%50)*.1f,1.2f+(r.Next()%50)*.1f};
        t.r=r.Value()*.01f;
        t.angle=r.Value()*.001f;
        t.speed=(i%9==0 ? -1.f : 1.f)*(4.f+r.Next()%17);
        t.gravity=r.Value()*.02f;
        for (auto& v:t.rotation) v=r.Value()*.001f;
        t.columns=int(r.Next()%10)-2;
        t.rows=int(r.Next()%10)-2;
        t.color=r.Next();
        t.other=r.Next();
        t.segments=r.Next()%21;
        if (i%6==0) t.x.x=1.25f;
        Test(t,i);
    }
    return 0;
}
} // namespace debugdraw
