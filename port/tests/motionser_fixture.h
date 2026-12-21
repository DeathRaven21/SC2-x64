#pragma once
#include "entityser_fixture.h"

namespace motionser {
using entityser::U;
using entityser::Check;
using entityser::Scalar;
struct Data {
    U i;
    int Integer(U off) const { return int(0x80000000u+i*0xf0ec4127u+off*0x2cc70173u); }
    float Real(U off) const { return Scalar(i+off/4); }
    bool Flag(U off) const { return ((i>>(off-0x8c))&1)!=0; }
    U Platform() const { return i%3; }
    bool Request() const { return (i&2)!=0; }
    bool Unit() const { return i%7!=0; }
    bool Direct() const { return i%5<3; }
    bool Defaults() const { return i%13==0; }
};
} // namespace motionser
