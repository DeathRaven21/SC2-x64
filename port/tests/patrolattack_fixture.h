#pragma once
#include "float_fixture.h"

namespace patrolattack {
using U=std::uint32_t;
using floats::Bits;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U x) { std::printf(" %x",x); }
struct Data {
    U enabled,allowed,choice,targets;
    bool navigating,form,moving,companion,attack,zero,noShape,dead,destroyed;
    float x;
    explicit Data(U n) {
        U seed=n*2654435761u;
        auto pick=[&](U max){ return ((seed=seed*1664525u+1013904223u)>>12)%max; };
        enabled=pick(8);allowed=pick(8);choice=pick(4);
        targets=n%4<2?0:2+pick(92);
        form=n%4<2 || pick(2);
        navigating=n%4<2 || pick(2);
        moving=pick(4)==0;companion=pick(4)!=0;attack=pick(3)!=0;
        zero=n%2==0;noShape=n%8==0;dead=pick(7)==0;destroyed=pick(6)==0;
        x=6+pick(22);
        if (n%6==3) { allowed=7;enabled=5;choice=2;targets=87; }
        if (n%11==4) targets=10;
    }
};
template<class T> int Cases(int argc,char** argv) {
    T::Init();
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) {
        Data d(i);
        std::printf("%d",i);
        {
            T test(d);
            test.Vector();
            test.Acquire();
            test.Step(4);
            test.Step(5);
            test.Step(-2);
        }
        std::puts("");
    }
    T::Finish();
    return 0;
}
} // namespace patrolattack
