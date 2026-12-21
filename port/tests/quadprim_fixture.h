#pragma once
#include "float_fixture.h"
#include <cmath>
#include <utility>

namespace shapes {
struct Case {
    Rect rect,uv,clip;
    Point pivot,uvPivot;
    float angle,uvAngle;
    Vec origin,x,y,u,v;
    U color;
    float thickness,minHeight,maxDifference,sweep;
    unsigned segments;
    std::uint16_t heights[84];
};

void Test(Session&,const Case&);

inline int Run(int argc,char** argv) {
    int count=argc>1 ? std::atoi(argv[1]) : 512;
    floats::Random r{0x45adb0};
    auto coord=[&] { return r.Value()*.005f; };
    auto vec=[&] { return Vec{coord(),coord(),coord()}; };
    Session batch;
    for (int i=0;i<count;++i) {
        Case t{};
        float a=r.Value(),b=r.Value();
        float w=std::fabs(r.Value())+1.f,h=std::fabs(r.Value())+1.f;
        t.rect={a,b,a+w,b+h};
        t.clip=t.rect;
        switch (i%10) {
        case 0: break;
        case 1: t.clip={a+w,b,a+2*w,b+h}; break;
        case 2: t.clip={a-w,b-h,a+2*w,b+2*h}; break;
        case 3: t.clip={a+.3f*w,b+.2f*h,a+.8f*w,b+.9f*h}; break;
        case 4: t.clip={a+.5f*w,b-h,a+2*w,b+.8f*h}; break;
        case 5: t.clip={a-w,b-h,a-1,b-1}; break;
        case 6: t.rect.x1=a; break;
        case 7: std::swap(t.rect.y0,t.rect.y1); break;
        case 8: t.clip={a-w,b+.6f*h,a+.8f*w,b+2*h}; break;
        case 9: t.clip={a,b,a+w,b}; break;
        }
        float x=coord()*.5f,y=coord()*.5f;
        t.uv={x,y,x+.1f+std::fabs(coord()),y+.1f+std::fabs(coord())};
        if (i%9==0) t.uv={0,0,1,1};
        if (i%9==1) t.uv={-2,-1,2,2};
        if (i%9==2) t.uv={0,0,0,1};
        if (i%9==3) t.uv={.5f,.25f,.5f,1.25f};
        if (i%7==1) std::swap(t.uv.x0,t.uv.x1);
        if (i%7==2) std::swap(t.uv.y0,t.uv.y1);
        t.pivot={r.Value(),r.Value()};
        t.uvPivot={coord(),coord()};
        t.angle=i%7==0 ? 0.f : coord();
        t.uvAngle=i%7==1 ? 0.f : coord();
        t.origin={coord()+5,coord()+5,coord()+3};
        t.x=vec(); t.y=vec(); t.u=vec(); t.v=vec();
        if (i%8==0) t.y=t.x;
        if (i%8==1) t.y={-t.x.x,-t.x.y,-t.x.z};
        if (i%8==2) t.u={0,0,-1};
        if (i%8==3) t.u={};
        t.color=r.Next();
        t.thickness=coord();
        t.minHeight=coord()+3;
        t.maxDifference=i%4==0 ? 0.f : i%4==1 ? 1000.f : std::fabs(coord());
        t.segments=r.Next()%32;
        if (i%97==0) t.segments=257;
        t.sweep=coord()*2;
        for (auto& height:t.heights) height=std::uint16_t(r.Next()%1280);
        float du=coord(),dv=coord(),su=coord(),sv=coord();
        batch.SetUV(du,dv,su,sv);
        Test(batch,t);
        batch.Flush();
    }
    return 0;
}
} // namespace shapes
