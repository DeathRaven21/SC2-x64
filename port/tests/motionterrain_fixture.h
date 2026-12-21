#pragma once
#include "motionroute_fixture.h"
#include <algorithm>

namespace motionterrain {
using namespace placement;
using motionroute::Quat;
using motionroute::Pose;
using B=std::uint8_t;
struct Data : Sample {
    B costs[dim*dim];
    bool linked,dead,agent,skip,request,upright,sink;
    U movement;
    float sx,sz,height,offset;
    Vector3 normal,first,second;
    float platform[12]{-4,-4,0,4,-4,0,-4,4,0,4,4,0};
    Pose pose;
    float Signed() { return float(int(Next()%17)-8)*.03125f; }
    explicit Data(U i):Sample(i) {
        linked=Next()%4==0;
        dead=Next()%7==4;
        agent=Next()%3!=1;
        skip=Next()%7==0;
        request=Next()%8!=6;
        upright=Next()%6==5;
        sink=Next()%9==1;
        movement=i%3==0 ? 7:i%3==2 ? 8:1;
        sx=.5f+float(Next()%12)*.25f;
        sz=.25f+float(Next()%16)*.25f;
        height=12.f+Signed();
        offset=Signed()*4;
        normal={0,1,0};
        first={Signed(),0,Signed()};
        second={Signed(),Signed(),Signed()};
        for (int j=2;j<12;j+=3) platform[j]=i%13 ? 1+Signed():0;
        active=Next()%5!=0;
        water=2.125f;
        for (auto& c:costs) c=B(Next()%4 ? 20:254+Next()%2);
        for (int z=0;z<=dim;++z) for (int x=0;x<=dim;++x) {
            int value=i%5==0 ? 256:i%5==1 ? 128*(x>7 ? 10:1):i%5==2 ? int(Next()%2048):
                      i%5==3 ? 16*x+6*z+40:256+int(Next()%32);
            heights[z*(dim+1)+x]=std::uint16_t(value);
        }
        constexpr Quat q[]{{1,0,0,0},{.8f,0,.6f,0},{-.5f,.5f,.5f,-.5f},{0,1,0,0},
                           {.70710677f,0,-.70710677f,0},{.96f,.28f,0,0}};
        auto coord=[&] { return i%7==3 ? Next()%16+.25f:8.f+Signed()*8; };
        pose={q[Next()%6],{coord(),9.5f,coord()}};
    }
};
inline void Show(Pose p,float height,Vector3 normal,bool update,bool platform) {
    for (float v:{p.rotation.w,p.rotation.x,p.rotation.y,p.rotation.z}) Word(Bits(v));
    Point(p.position);
    Word(Bits(height));Point(normal);
    Word(update);Word(platform);
}
template<class Driver> int Run(U n) {
    Driver d;
    for (U i=0;i<n;++i) {
        Data data(i);
        Word(i);
        d.Begin(data);
        d.Tick(false);
        d.Tick(true);
        std::puts("");
    }
    return 0;
}
} // namespace motionterrain
