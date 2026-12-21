#pragma once
#include "float_fixture.h"

namespace unitsample {
using U=unsigned;
using floats::Bits;
inline void Show(U x) { std::printf("%x ",x); }

struct Trial {
    U i,mask;
    explicit Trial(U n):i(n),mask((n+7)*0x9e3779b9u) {}
    bool Flag(U bit) const { return (mask>>bit)&1; }
    U Word(U index) const { return (mask+index*0x71419329u)^0xa785ae1du; }
    bool Refresh(U pass) const { return pass?Flag(2):i%5!=0; }
    U Count(U pass) const { return pass?(mask>>7)%4:3; }
    bool Slot(U pass,U j) const { return !Flag(10+3*pass+j); }
    bool Blueprint(U pass,U j) const { return Flag(16+3*pass+j); }
    U Layer(U j) const { return 1u<<((mask+j)%5); }
    U Key(U j) const { return Flag(23+j)?Layer(j):0x7f; }
    U Ordinal(U j) const { return (Word(j)%200)+1; }
    // The x86 default constructor 0x61bcc0 leaves +0x12c untouched.
    // A null slot has a defined enabled flag only after a previous sample.
    U Known(U pass) const {
        U mask=0;
        for (U k=0;k<=pass;++k) {
            if (!Refresh(k) || !Flag(30+k) || (k && (Flag(26) || Flag(27)))) continue;
            for (U j=0;j<Count(k);++j) if (Slot(k,j)) mask|=1u<<j;
        }
        return mask;
    }
    U Radius(U j) const {
        static const U cases[]{0x80000000,0xbf800000,0,0x43200000,0x7f800000,0x7f834567};
        return cases[(i+j)%6];
    }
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
} // namespace unitsample
