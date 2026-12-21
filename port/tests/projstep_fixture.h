#pragma once
#include "projsweep_fixture.h"
namespace projsweep {
struct Frame {
    Vec velocity,pending,gravity,spin,scale,change;
    float w=1,x=0,y=0,z=0,accel,speed,damping,rate;
    U expiration,tick,limit,prior;
    bool hold,align,upright,track,stored,lost;
    explicit Frame(const Scene& s) {
        floats::Random r{s.flags};
        auto f=[&] { return float(int(r.Next()%8193)-4096)/4096; };
        auto v=[&] { return Vec{f(),f(),f()}; };
        velocity=(s.end-s.start)*10.f;pending=v()*13.f;
        gravity=v()*9.8f;spin=s.flags&512 ? v()*6.f:Vec{};
        change=v();scale=Vec{1,1,1}+v();
        switch ((s.flags>>10)&3) {
            case 1: w=.8f;x=-.6f;break;
            case 2: w=.6f;y=.8f;break;
            case 3: w=.5f;x=-.5f;y=.5f;z=.5f;break;
            default: break;
        }
        accel=f()*5;speed=s.flags&4096 ? 31.f:0;
        damping=.5f+f()*.25f;rate=(1+f())*75.f;
        tick=100+(r.Next()&255);
        expiration=s.flags&8192 ? ~0u:s.flags&16384 ? tick:tick+1;
        prior=(s.flags>>15)&3;limit=(s.flags>>17)&3;
        hold=s.flags&(1<<19);align=s.flags&(1<<20);upright=s.flags&(1<<21);
        track=s.flags&(1<<22);stored=(s.flags&(7<<23))==0;lost=s.flags&(1<<26);
    }
};
} // namespace projsweep
