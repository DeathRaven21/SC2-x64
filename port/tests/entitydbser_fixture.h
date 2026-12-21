#pragma once
#include "entityser_fixture.h"

namespace entityser {
struct Batch {
    U i;
    U Units() const { return i*3%5; }
    U Count() const { return Units()+((i>>3)&1); }
    U Prefix(U j) const { return j<Units()?((i+11*j)&31)<<20:0x5ff00000u; }
    bool Pending(U j) const { return (i>>j)&1; }
    U Sets() const { return (i>>1)%4; }
    U SetIndex(U j) const { return (i+2*j)%3; }
    bool Reserved() const { return i%7==0; }
    static constexpr U reservation=0x2ff00000;
};
} // namespace entityser
