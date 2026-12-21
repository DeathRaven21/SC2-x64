#pragma once
#include "entityser_fixture.h"

namespace transportrecords {
using entityser::Check;
using entityser::Scalar;
using entityser::U;
constexpr U count=4;
struct Data {
    U i;
    U Index() const { return i*i*0x71ce219u; }
    U Child() const { return ~(i*(i+17)); }
    U Point() const { return 0xc70641fe*i; }
    U Link() const { return i%(count+1); }
    U Pending() const { return i/3%(count+1); }
    U Member(U j) const { return (i+j)%count; }
    bool Active() const { return (i&2)!=0; }
    float Value(U j) const { return Scalar(i*31+j); }
};
} // namespace transportrecords
