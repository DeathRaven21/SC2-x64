#pragma once
#include "float_fixture.h"

namespace blipframe {
using U=unsigned;
using floats::Bits;
inline void Show(U n) { std::printf("%x ",n); }

struct Trial {
    U i,mask,viewer,slot;
    explicit Trial(U n):i(n),mask((n+19)*0x9e3779b9u),viewer(n%3),slot((n/3)%3) {}
    bool Flag(U bit) const { return (mask>>bit)&1; }
    U Word(U n) const { return (i+n)*0x1213b31u; }
    U Value(U n) const {
        constexpr U bits[]{0x80000000,0,0x7fa07852,0xffc02000,0x3f19999a,0x453ff773,0x39};
        return Flag(17)?Word(n):bits[(n+i)%7];
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):1024;
    for (U i=0;i<n;++i) {
        Show(i);
        Driver driver;
        driver.Play(Trial(i));
        std::putchar('\n');
    }
    return 0;
}
} // namespace blipframe
