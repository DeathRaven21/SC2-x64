#pragma once
#include "entityser_fixture.h"

namespace unitrecords {
using entityser::Check;
using entityser::U;
using entityser::Scalar;
struct Data {
    U i;
    bool Formation() const { return i&1; }
    U Link() const { return (i/2)%3; }
    U Word() const { return i*0x971fdeabu; }
    bool Flag() const { return i&8; }
    U Count() const { return (i*17)%13; }
    U Source(U j) const { return (i+3*j)%4; }
    U Tick(U j) const { return Word()+j*0x77665543u; }
    float Amount(U j) const { return Scalar(i+j*13+5); }
};
} // namespace unitrecords
