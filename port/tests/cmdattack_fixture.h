#pragma once
#include "float_fixture.h"

namespace attack {
using U=std::uint32_t;
using floats::Bits;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U x) { std::printf(" %x",x); }
inline void Vec(const void* p) {
    U words[3];std::memcpy(words,p,sizeof words);
    for (auto w:words) Show(w);
}
struct Data {
    U i,order,event,status,refuse,group;
    bool point,mobile,motion,gun,attacker,nav,direct,formed,peer,first,canFly,hover,airborne;
    bool unlock,unpack,close,inRange,clear,hold,inHover,bypass,patrol,linked,late;
    float x,z,limit,engage,weapon,peerRange,brake;
    explicit Data(U n) : i(n) {
        U seed=n*2654435761u;
        auto pick=[&](U max) { return ((seed=seed*1664525u+1013904223u)>>11)%max; };
        auto flip=[&]() { return pick(2)!=0; };
        event=n%10;status=pick(3);refuse=pick(5)?0:1+pick(7);
        point=!pick(5);mobile=!point && flip();motion=pick(5)!=0;
        gun=pick(4)!=0;attacker=gun || flip();nav=pick(7)!=0;direct=pick(3)!=0;
        formed=flip();peer=flip();first=flip();canFly=!pick(3);hover=canFly && flip();
        airborne=canFly && flip();unlock=flip();unpack=flip();close=!pick(4);
        inRange=flip();clear=pick(4)!=0;hold=flip();inHover=flip();bypass=flip();
        patrol=!pick(6);linked=!pick(5);late=flip();group=nav && pick(3)==0 ? 1+pick(3):0;
        x=2+pick(24);z=2+pick(24);limit=pick(24)*.75f;engage=pick(5)?0.f:12.f;
        weapon=4+pick(10);peerRange=6+pick(8);brake=pick(20);
        order=patrol?20:formed?13:12;
    }
};
template<class Runner> int Cases(int argc,char** argv) {
    Runner::Init();
    int n=argc>1?std::atoi(argv[1]):8192;
    for (int i=0;i<n;++i) {
        std::printf("%d",i);
        Data d(i);
        Runner r(d);
        r.State();
        r.Run(d);
        r.State();
        r.Measure(d);
        r.State();
        r.Events(d);
        r.State();
        r.Retarget(d);
        r.State();
        r.Destroy();
        std::puts("");
    }
    Runner::Finish();
    return 0;
}
} // namespace attack
