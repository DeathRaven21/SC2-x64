#pragma once
#include "skirmres_fixture.h"

namespace skirmbase {
using skirmres::Bits;
using skirmres::Value;
using skirmres::U;
constexpr const char* Ids[]{
    "uul0002","ucl0002","uil0002","uub0001","uub0002","uub0003","uub0011","uub0012",
    "ucb0001","ucb0002","ucb0003","ucb0011","ucb0012","uib0001","uib0002","uib0011",
    "uib0003","UUL0002","UUB0002","misc","mixed"
};
struct Deposit { int x,z,x1,z1,type; };
constexpr Deposit Points[]{
    {0,0,4,4,1},{3,3,8,7,1},{5,5,6,8,1},{4,4,3,6,1},{6,4,6,5,1},{0,0,4,4,2}
};
struct Trial {
    U i;
    const char* Name() const { return Ids[i%21]; }
    const char* Key() const { return i%7==5 ? "missing":Name(); }
    float X() const { return float(int(i%17)-2)*.5f; }
    float Z() const { return float(int(i%11)-1)*.75f; }
    float Target() const {
        constexpr float targets[]{0,.2f,1.f/3.f,.5f,.7f,1,1.25f};
        return targets[(i/3)%7];
    }
    U Num() const { return (i/2)%7; }
    int Limit() const { return int((i/11)%5)-1; }
    unsigned Mass() const { return (i/5)%6; }
};

template<class T> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        T f;
        f.Prepare(Trial{i});
        f.Dump();
        if (i%13==8) f.Remove();
        else f.Destroy();
        f.Dump();
        f.Destroy();
        f.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace skirmbase
