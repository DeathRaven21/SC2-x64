#pragma once
#include "entityser_fixture.h"

namespace projser {
using entityser::Check;
using entityser::Scalar;
using entityser::U;
struct Data {
    U i;
    int Version() const { return i%3==0?0:1; }
    U Id() const { return 0x10000000+i; }
    bool Listen() const { return (i&2)!=0; }
    U Link(U j) const { return (i/(j==0?1:j==1?3:9))%3; }
    U Integer(U k) const { return 0x79177293u*(i+1)+k*0xf11b9a35u; }
    bool Flag(U k) const { return ((Integer(3)>>k)&1)!=0; }
    std::string DamageType() const { return entityser::Name(i); }
    U Impact() const { return i%12; }
    U TargetType() const { return (i/13)%3; }
};
} // namespace projser
