#pragma once
#include "navsteer_fixture.h"
#include <cmath>

namespace navadvance {
using namespace navsteer;
struct Frame : Data {
    float turnDelta,accel,vx,vz,fx,fz,px,pz,multiplier,turnDistance,body,scale;
    float target,dt,initial,delta;
    U state,contacts;
    B groupSkip,pushFlag,through;
    bool direct;
    explicit Frame(U i):Data(i) {
        state=i%3 ? i/3%8 : 1;
        accel=float(Next()%16)*.375f;
        max=float(Next()%64)*.25f;
        rate=float(Next()%50)*.125f;
        brake=brake<0 ? 0 : brake;
        speed=std::abs(speed);
        turnDistance=float(Next()%23)*.5f;
        radius=std::abs(radius)*.25f;
        body=float(Next()%18)*.25f;
        heading=heading*.5f;
        turnDelta=i%4 ? .5f:-.25f;
        target=i%9==4 ? heading : i%13 ? heading*-.8f:heading+.0009f;
        auto rnd=[this](){return float(int(Next()%21)-10)*.125f;};
        fx=i%13 ? rnd():.6f;fz=i%13 ? rnd():-.8f;
        bool still=Next()%3!=1;
        vx=still ? 0.f:rnd();vz=still ? -0.f:rnd();
        px=rnd()*3;pz=rnd()*3;
        initial=rnd();delta=rnd();
        groupSkip=Next()%4==0;
        pushFlag=Next()%4;
        contacts=Next()%5;
        through=Next()%7;
        direct=Next()%3!=2;
        scale=float(Next()%10)*.125f;
        multiplier=rnd();
        constexpr float steps[]{.1f,.0025f,.5f,.016f,.07f,.25f};
        dt=steps[Next()%6];
        if (i%29==0) {goal[0]=x;goal[1]=z;}
        if (i%11==0) {goal[0]=x+.125f;goal[1]=z-.0625f;}
        if (i%17==0) {goal[0]=x-.6f;goal[1]=z+.8f;}
    }
};
template<class T> int Cases(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):8192;
    for (U i=0;i<count;++i) {
        Frame d(i);
        std::printf("%u",i);
        T a(d);
        a.Point(d);
        if (i%4==0) {
            constexpr float delta[]{0.f,.000999f,.001f,.001001f,-.001f,-.001001f,
                                    NAN,INFINITY,-INFINITY,1e23f};
            Frame probe(i);
            probe.x=probe.z=probe.goal[1]=0.f;
            probe.goal[0]=delta[i/4%10];
            T(probe).Point(probe);
        }
        for (int j=0;j<3;++j) a.Advance(d);
        std::puts("");
    }
    return 0;
}
} // namespace navadvance
