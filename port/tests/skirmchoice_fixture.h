#pragma once
#include "skirmres_fixture.h"
namespace skirmchoice {
using skirmres::U;
using skirmres::Value;
constexpr U N=8;
struct Trial {
    U i;
    U Tick() const { constexpr U ticks[]{0,1,1799,1800,1801,3600,~0u};return ticks[(i/5)%7]; }
    U Seed() const { return i*0x56319u+17; }
    int Priority(U j) const { return i%3==0 ? 6:i%3==1 ? 10-int(j/3):-int(j); }
    bool Eligible(U j) const { return i%17==0 || (i*3+j)%4!=2; }
    bool Engineer(U j) const { return (i+j)%2==0; }
    bool Startup(U j) const { return ((i+j)%5)==0; }
    bool Shared(U j) const { return ((i+3*j)%5)>1; }
    U Limit(U j) const { return i%17==0 ? 0:(i*3+j)%4; }
    U Maximum(U j) const { return i%17==0 ? 0:(i*7+j)%6; }
    U Groups(U j) const { return i%17==0 ? 0:((j+i)%4); }
    bool Announce(U j) const { return (i%7!=1 || Groups(j)<3) && (i+j)%3==0; }
    bool Cached(U j) const { return (i>>j)&1; }
    bool Dynamic() const { Value(200);return i%5<2; }
    U Index(U group,U item) const {
        return group==0 ? item:group==1 ? 2:(i%7==1 ? 80:3);
    }
};
template<class T> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):384;
    T f;
    for (U i=0;i<n;++i) {
        Trial d{i};
        f.Prepare(d);
        for (U j=0;j<N;++j) f.Test(j);
        for (U j=0;j<6;++j) f.Pick(j&1);
        f.Undo(i%(N+1));
        std::puts("");
    }
    return 0;
}
} // namespace skirmchoice
