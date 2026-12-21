#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <cstdlib>

namespace iconpass {
using U=std::uint32_t;
using floats::Print;
constexpr unsigned Count=23;
constexpr int area[]{2,4,80,96};
struct Entity {
    U id=0,flags=0,toggles=0,disabled=0,priority=0;
    bool dead=false,building=false,mobile=false,fly=false,carrier=false;
    bool attached=false,stunned=false,paused=false,hasIcon=true,custom=false;
    bool selected=false,mesh=false,draw=true,unit=true;
    float limit=0;
    gpg::Vector3 position{},previous{};
};
struct Sample {
    int tick,viewer,focusArmy,hover;
    bool enabled,nis,always,zoomTest,showAttached;
    float fraction,width,height,zoom,maximum,zoomCutoff;
    gpg::Vector3 focus;
    gpg::Vector4 scaled;
    U allies[3]{1,3,4};
    Entity entities[Count];
};
template<class Check> int Run(int argc,char** argv,Check check) {
    floats::Random rng{0x3661319f};
    int n=argc>1?std::atoi(argv[1]):1024;
    for (int i=0;i<n;++i) {
        Sample s{};
        s.tick=i;
        s.viewer=i%13==10?-1:i%3;
        s.focusArmy=i%17==9?-1:(i/3)%3;
        s.hover=i%int(Count+1);
        s.enabled=i%11!=2;s.nis=i%19!=1;
        s.always=i%8==1;
        s.zoomTest=i&2;
        s.showAttached=i&4;
        s.fraction=(i%17)*.0625f;
        s.width=(i%2)?1024:1377;
        s.height=(i%2)?768:737;
        s.focus={.25f,-1.5f,3};
        s.scaled={40,-10,50,20};
        s.zoom=295+i%51;
        s.maximum=i%7==3?215:280;
        s.zoomCutoff=i%11==1?s.zoom:320;
        for (unsigned j=0;j<Count;++j) {
            auto& e=s.entities[j];
            e.id=((j%3)<<20)+j+1;
            e.flags=(rng.Next()&0x18)|(j==21 ? 0x20 : 0);
            e.disabled=rng.Next()&0x1ff;
            e.toggles=(i%7==5?0:1u<<((i+j)%9));
            e.priority=j%3==1?65:j%3==2?64:127;
            e.dead=j==19;
            e.building=j==10 || j==18;
            e.mobile=j%6;
            e.fly=j%2==0;
            e.carrier=j==6 || j==7 || (i%7==5 && j==20);
            e.attached=e.carrier || j==8 || j==9;
            e.paused=j==13;
            e.stunned=j==12 || j==16;
            e.hasIcon=j!=11;
            e.custom=j==14 || j==5;
            e.unit=j!=18 && j!=22;
            e.selected=(rng.Next()&7)==0 && e.unit;
            e.mesh=i%3!=0 && (rng.Next()&3)!=0;
            e.draw=j%4!=3;
            e.limit=(j%3==1)?195.f:(j%3==2)?195.01f:192.f;
            float x=j==1?1.9f:j==2?80.f:j==3?79.9f:float(j+20);
            float z=j==4?3.8f:j==5?96.f:float(j+20);
            e.position={x,5,z};
            e.previous={x*1.05f,2,z*1.05f};
        }
        Print(U(i));
        check(s);
        std::puts("");
    }
    return 0;
}
} // namespace iconpass
