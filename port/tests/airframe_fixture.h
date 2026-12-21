#pragma once
#include "ballistic_fixture.h"
#include "flight_fixture.h"

namespace airframe {
using flight::U;
using flight::Show;
using flight::Bits;
using flight::Check;
using gpg::Vector3;
using Vec=Vector3;
inline void Dump(const void* data,unsigned count) {
    for (unsigned j=0;j<count;++j) {
        U v;
        std::memcpy(&v,static_cast<const unsigned char*>(data)+4*j,4);
        Show(v);
    }
}
constexpr const char* script=R"lua(
result=''
actor={
 OnMotionHorzEventChange=function(self,new,old) result=result..'H'..new..old end,
 OnMotionVertEventChange=function(self,new,old) result=result..'V'..new..old end,
 OnMotionTurnEventChange=function(self,new,old) result=result..'T'..new..old end,
 OnMotionStateChange=function(self,new,old) result=result..'S'..new..old end,
 OnLayerChange=function(self,new,old) result=result..'L'..new..old end
}
)lua";

struct Sample : ballistic::Trial {
    U index,tick,approach,mode,target,vertical,turn;
    bool wing,through,transport,hover,stopped;
    bool armed=false,automatic=false,blockedSite=false,restricted=false;
    bool formation=false;
    Vec point{};
    float cap,elevation,look,rate,lift,start,landing,heading,offset;
    Vec direction,goal,drift;
    explicit Sample(U i):Trial(i),index(i) {
        tick=100+Next()%512;
        movement=2;dead=i%37==3;layer=i%9==1 && !dead ? 1:16;
        auto v=[&](){return float(int(Next()%257)-128)/128;};
        agent=true;wing=i&1;through=i&2;transport=i%7==0;hover=i%11==0;stopped=i%13<5;
        approach=i%7<2?i%7+1:0;
        mode=i%7==1?int(Next()%7+1):0;
        vertical=i%5;turn=i%3;
        cap=1+float(Next()%15)*.5f;
        elevation=3+float(Next()%8);
        rate=1.2f+v();look=1+v()*.85f;lift=1.4f+v();
        offset=v()*.625f;heading=v()*3.1f;
        start=1.25f+v();
        bool close=i%4<2;
        target=i%6<2 ? 1:i%6==3?0:16;
        landing=i%8==0 ? 2.5f+v():std::numeric_limits<float>::infinity();
        pose.p.y=layer==1 ? 2.f:2.f+(i%17==0 ? .03125f:3.f+v()*3);
        auto p=pose.p;
        previous=p-velocity;
        goal=close ? p+Vec{v()*.25f,0,v()*.25f}:p+Vec{v()*7,0,v()*7};
        if (i%13==0) goal=p;
        direction=i%9==0 ? Vec{}:Vec{v(),0,v()};
        drift=i%5==0 ? Vec{v()*.1875f,0,v()*.1875f}:Vec{};
        if (i%8==1) { pose.w=1;pose.x=pose.y=pose.z=0; }
        armed=i%5==3 && !dead;
        automatic=i%5==1 && !dead;
        formation=i%5==2 && i%4!=0 && !dead;
        if (formation) { target=16;mode=0;approach=0; }
        if (armed) {
            layer=target=16;
            wing=true;approach=0;vertical=0;
            point={p.x+v()*3,2.f,p.z+v()*5};
            restricted=i%4==0;
        } else if (automatic) {
            layer=target=16;
            approach=mode=0;start=2;
            goal=p;drift={};
            blockedSite=i%3!=0;
        }
        for (auto& h:heights) h=std::uint16_t(Next()%129+192);
    }
};
template<class World> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):1024;
    World world;
    for (U i=0;i<count;++i) {
        Sample t(i);
        std::printf("%u ",i);
        world.Test(t);
        std::puts("");
    }
    return 0;
}
} // namespace airframe