#pragma once
#include "motionwater_fixture.h"

namespace motionsurface {
using namespace motionwater;
struct Sample : Trial {
    U seed,tick,goal;
    bool hover,jump,fall,proceed;
    float altitude,climb,ceiling;
    float slope,accel,wobble,limit,diveSpeed;
    Vector3 prior,target;
    explicit Sample(U i):Trial(i) {
        seed=Next();
        tick=i%21;
        jump=i%3==2;
        hover=i%3==0;
        fall=i%7==0;
        movement=hover ? 7:jump ? 8:(i%5 ? 5:3);
        if (hover || movement==3) states=0;
        else states=std::uint64_t((i/2)%4)<<10;
        agent=!fall && !states && i%4<2;
        proceed=Next()%5!=2;
        layer=hover ? 1:((states&2048) ? 4:8);
        goal=layer==4 ? 8:4;
        if (jump) {
            layer=(states&2048) ? 1:16;
            goal=layer==1 ? 16:1;
        }
        ceiling=i%17 ? 1+Next()%20:0;
        altitude=(Next()%11)*.1f*ceiling;
        climb=Next()%71*.5f;
        slope=Signed()*10;accel=.5f+float(Next()%35)*.2f;
        wobble=Signed();limit=Next()%14*.015625f;
        prior={Signed(),Signed(),Signed()};
        target={Signed(),Signed(),Signed()};
        diveSpeed=Next()%18*.375f;
        if (i%4==0) speed={};
        if (i%17==3) speed={-0.f,0,0};
        if (i%11==0) tilt={};
        active=true;water=8;
        offset=hover ? Signed():(i%13 ? -1-Signed()*3:0);
        depth=hover ? 0:-float(Next()%16)*.0625f;
    }
};
template<class Driver> int Run(U n) {
    for (U i=0;i<n;++i) {
        Sample t(i);
        Driver d;
        d.Init(t);
        for (U j=0;j<(t.fall?1:4);++j) {
            Word(i);Word(j);
            d.Step(t,j);
            std::puts("");
        }
    }
    return 0;
}
} // namespace motionsurface
