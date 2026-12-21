#pragma once
#include "entityser_fixture.h"

namespace shieldser {
using entityser::Check;
using entityser::Scalar;
using entityser::U;
struct Data {
    U i;
    U Members() const { return (i/3)%7; }
    U Panels() const { return (i*7)%11; }
    U Owner() const { return i%4; }
    int Version() const { return i%3==0?0:1; }
    bool Restore() const { return (i&1)!=0; }
    bool Active() const { return (i&2)!=0; }
    bool HasPanels() const { return (i&4)!=0; }
    U Shape() const { return (i/5)%3; }
    std::string Texture() const { return Owner()?std::string{}:entityser::Name(i+3); }
    U Tick() const { return 0xf1382099u*i; }
    U Id() const { return 0x40000000+i; }
    U Ordinal(U j) const { return i*16+j; }
};
} // namespace shieldser
