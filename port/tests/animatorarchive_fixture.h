#pragma once
#include "armser_fixture.h"
#include "aniresource_fixture.h"

namespace animatorarchive {
using anires::Check;
using actorser::U;
struct Sample : armser::Sample {
    explicit Sample(actorser::Sample row) : armser::Sample(row) {}
    bool Clip() const { return k%7!=3; }
    bool Events(U i) const { return Bit(i,12); }
    U MaskSize(U i) const {
        constexpr unsigned lengths[]{0,1,31,32,33,65,129,223};
        return lengths[(k+3*i)%8];
    }
    bool Mask(U i,U bit) const { return Bit(i+17*bit,bit%31); }
    int Control(U i) const { return Bit(i,5) ? int(k+i)+13:-1; }
    int Next(U i) const { return int(Bits(i)%43)-1; }
    int Serial(U i) const { return int(Bits(i+8)); }
};
} // namespace animatorarchive
