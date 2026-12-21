#pragma once
#include "float_fixture.h"

namespace cmdmove {
using U=std::uint32_t;
using floats::Bits;
inline void Check(bool b) { if (!b) std::abort(); }
inline void Show(U n) { std::printf(" %x",n); }
inline void Point(float x,float z) { Show(Bits(x));Show(Bits(z)); }
inline void Adjust(float* p,bool army) {
    Show(0x700+army);Show(Bits(p[0]));Show(Bits(p[1]));Show(Bits(p[2]));
    p[0]+=.25f;p[2]-=.75f;
}
struct Data {
    U kind,count,queueType,first,second,event,commandEvent;
    bool form,nav,success,explicitCommand,fixed,reserve,adjust,agent,equal;
    bool transport,related,transportation,immobile,unpack,attacker,army;
    float point[3]{8.25f,2,11.75f},goal[2]{8.25f,11.75f},radius=0;
    explicit Data(U n) {
        U seed=n*2654435761u;
        auto pick=[&](U count){ return ((seed=seed*1664525u+1013904223u)>>12)%count; };
        kind=n%7;form=kind>=4;count=pick(3);
        queueType=pick(48);first=pick(46);second=pick(46);
        success=n%13!=0;
        nav=form || n%11!=0;
        explicitCommand=n&1;fixed=n&2;reserve=n&4;adjust=n&8;army=n&16;
        event=pick(6);commandEvent=pick(2);
        agent=form || n%3!=0;
        equal=pick(3)==0;
        transport=pick(2);related=n%5!=0;transportation=pick(2);
        immobile=pick(2);unpack=pick(2);attacker=pick(2);
        if (n%3==0) { goal[0]=12;goal[1]=9; }
        if (n%3==1) { goal[0]=9.25f;goal[1]=11; }
        if (kind==3) radius=pick(18)*.5f;
        if (n%43==0) { point[0]=-0.0f;goal[0]=0; }
        if (n%47==0) point[2]=floats::FromBits(0xff812345);
    }
};
template<class Runner> int Cases(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):512;
    Runner::Init();
    for (int i=0;i<n;++i) {
        Data d(i);
        Show(i);
        Runner r(d);
        r.Snapshot();
        r.Step();
        r.CommandEvent(d.commandEvent);
        r.NavEvent(d.event);
        r.Step();
        r.Destroy();
        std::putchar('\n');
    }
    Runner::Finish();
    return 0;
}
} // namespace cmdmove
