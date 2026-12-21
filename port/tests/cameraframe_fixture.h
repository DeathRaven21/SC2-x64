#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <algorithm>

namespace camframe {
using floats::Print;
using gpg::Vector3;
struct Trial {
    int mode;
    float width,height,dt,range,target,yaw,pitch,farZoom,nearFov,farFov;
    Vector3 goal;
    float x,y;
    bool defeated,rotate,reset,cursor,wet,cinematic,lockFocus,lockFov,spinPitch;
};

template<class Heights,class Test>
int Run(int argc,char** argv,Test check) {
    Heights terrain(128,128);
    for (int z=0;z<terrain.Height();++z)
        for (int x=0;x<terrain.Width();++x)
            terrain.Data()[z*terrain.Width()+x]=uint16_t(64+((x+z*2)%63)*3);
    terrain.UpdateRanges({0,0,128,128});
    floats::Random r{0x9bec00};
    for (int i=0,n=argc>1?std::atoi(argv[1]):2048;i<n;++i) {
        auto pick=[&](float low,float high) {return low+float(r.Next()%16384)*(high-low)/16384;};
        Trial t{};
        t.mode=i%9==4?4:0;
        t.width=float((2+r.Next()%6)*256);
        t.height=float((2+r.Next()%6)*144);
        t.dt=i%8==0?1.f/60:pick(.001f,.3f);
        t.range=pick(18,180);
        t.target=i%5==0?t.range:pick(1,210);
        t.yaw=pick(-3.14f,3.14f);
        t.pitch=pick(.1f,1.55f);
        t.farZoom=i%3?80.f:-1.f;
        t.nearFov=i%7?60.f:pick(37,72);
        t.farFov=i%7?60.f:pick(53,75);
        t.goal={pick(-22,150),pick(0,32),pick(-22,150)};
        t.x=pick(-10,t.width+10); t.y=pick(-10,t.height+10);
        t.defeated=(i&1)!=0;
        t.rotate=(i&2)!=0;
        t.reset=t.rotate && (i&4)!=0;
        t.cursor=(i&8)!=0;
        t.wet=(i&16)!=0;
        t.cinematic=(i&32)!=0;
        t.spinPitch=i%11!=3;
        t.lockFocus=i%13==1;
        t.lockFov=i%17==6;
        check(t,terrain);
        std::putchar('\n');
    }
    return 0;
}
} // namespace camframe
