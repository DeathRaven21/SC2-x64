#pragma once
#include "float_fixture.h"

namespace unitframe {
using U=unsigned;
using floats::Bits;
inline void Show(U x) { std::printf("%x ",x); }

struct Trial {
    U i,mask;
    explicit Trial(U n):i(n),mask((n+7)*0x9e3779b9u) {}
    bool Flag(U bit) const { return (mask>>bit)&1; }
    U Word(U index) const { return (mask+index*0x71419329u)^0xa785ae1du; }
    U Cached(U j) const { return (mask>>(j*5))%17; }
    U Count(U j) const { return (mask>>(j*7+1))%23; }
    int Pick(U j,U k) const { return int((Word(j+k)>>(k%8))%10)-2; }
    bool Present(U j) const { return Flag(j+2); }
    bool Dirty(U j) const { return Flag(j+5); }
};
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Show(i);
        Driver d;
        d.Play(Trial(i));
        std::putchar('\n');
    }
    return 0;
}
} // namespace unitframe
