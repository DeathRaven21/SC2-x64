#pragma once
#include "float_fixture.h"

namespace patrol {
using U=std::uint32_t;
using floats::Bits;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U x) { std::printf(" %x",x); }
inline void Goal(const void* g) {
    U words[9];
    std::memcpy(words,g,sizeof words);
    for (auto x:words) Show(x);
}
struct Data {
    U current,last,prior,count,agentMode,event;
    float scan,margin,x,z;
    bool form,aggressive,agent,navigator,success,unpack,immobile,attacker,terminate,change,alt;
    explicit Data(U n) {
        auto seed=n*2654435761u;
        auto pick=[&](U max) { return ((seed=seed*1664525u+1013904223u)>>11)%max; };
        current=n%3==0?18:n%3==1?20:19;
        last=pick(3)*2+16;
        prior=pick(3)*2+16;
        count=pick(2)+1;
        agentMode=pick(8);
        event=pick(6)-1;
        form=n%3==1;aggressive=n%3==2;
        agent=pick(2);navigator=n%29!=0;
        success=n%7!=0;
        unpack=pick(2);immobile=pick(2);attacker=pick(2);
        terminate=pick(5)==0;change=pick(2);alt=pick(2);
        scan=float(int(pick(80))-4)*.3f;
        margin=float(int(pick(30))-6)*.125f;
        x=6+pick(64)*.25f;
        z=7+pick(64)*.25f;
        if (n%23==0) { x=9.5f;z=10;alt=agent=false; }
    }
};
template<class Runner> int Cases(int argc,char** argv) {
    Runner::Init();
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) {
        Data d(i);
        std::printf("%d",i);
        Runner r(d);
        r.CheckStart();
        r.Step();
        if (d.navigator) {
            r.Step();
            if (d.change) r.NewCommand();
            r.Step();
            r.Event(d.event);
            if (!d.change) r.NewCommand();
            r.Step();
            r.UnknownState();
        }
        r.Destroy();
        std::puts("");
    }
    Runner::Finish();
    return 0;
}
} // namespace patrol
