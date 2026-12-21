#pragma once
#include "entityser_fixture.h"

namespace econeventser {
using entityser::Check;
using entityser::U;
using entityser::Scalar;

struct Data {
    U i;
    U Count() const { return i%7; }
    U Extra() const { return Count(); }
    bool HasRequest(U j) const { return (i^j)&1; }
    bool IsSet(U j) const { return (i+j*3)&2; }
    bool Alias() const { return Count()!=0 && (i&4); }
    int Remaining(U j) const { return (i+j)%3 ? int(i*311+j*37)-55035:0; }
    int Duration(U j) const { return int((j+1)*0x7654321u-i*0x3214567u); }
    float Amount(U j,U k) const { return Scalar(i*827+j*113+k); }
};
} // namespace econeventser
