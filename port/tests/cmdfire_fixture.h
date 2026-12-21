#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace cmdfire {
using U=std::uint32_t;
inline void Require(bool b) { if (!b) std::abort(); }
inline void Show(U n) { std::printf(" %x",n); }
inline U Bits(float f) { U n;std::memcpy(&n,&f,4);return n; }
inline void Point(float x,float y,float z) { Show(Bits(x));Show(Bits(y));Show(Bits(z)); }
inline void Adjust(float& x,float& y,float& z,bool army) {
    Show(0x400+army);
    Point(x,y,z);
    x+=1.5f;
    z-=.25f;
}
inline void TraceGoal(const int* r) {
    Show(0x600);
    for (int i=0;i<9;++i) Show(r[i]);
}
struct Data {
    bool attack,match,enabled,ammo,silo,nav,motion,army,alt;
    int status;
    float x,y,z,min,max;
    explicit Data(U n) {
        U seed=n*2654435761u;
        auto pick=[&](U count) { return ((seed=seed*1664525u+1013904223u)>>12)%count; };
        attack=n%17!=0;
        match=n%13!=0;
        enabled=n%11!=0;
        ammo=n%3!=0;
        silo=n%7!=0;
        nav=n%9!=0;
        motion=n%5!=0;
        army=n&1;
        alt=n&2;
        status=int(pick(3));
        x=float(int(pick(129))-64)*.125f;
        y=float(int(pick(17))-8);
        z=float(int(pick(129))-64)*.125f;
        min=float(pick(17))*.25f;
        max=5+float(pick(25))*.25f;
        switch (n%8) {
        case 0: x=y=z=0;min=1;break;
        case 1: x=min;z=0;break;
        case 2: x=max;z=0;break;
        case 3: x=5;z=2;min=1;max=4;break;
        case 4: min=10;max=13;status=0;break;
        case 5: min=0;max=1;status=0;break;
        }
    }
};
template<class Runner> int Cases(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):512;
    Runner::Init();
    for (int i=0;i<n;++i) {
        Show(i);
        Data d(i);
        Runner r(d);
        r.AmmoCheck(i);
        r.Create(d);
        r.Step(0,0,false);
        r.Step(1,-1,true);
        r.Step(1,0,false);
        r.Step(2,1,true);
        r.Step(2,1,false);
        r.Step(3,1,false);
        r.Step(3,1,true);
        r.Step(4,0,false);
        r.Step(4,0,true);
        r.Step(5,0,true);
        r.Destroy();
        std::putchar('\n');
    }
    Runner::Finish();
    return 0;
}
} // namespace cmdfire
