#pragma once
#include "transportcollections_fixture.h"

namespace transportser {
using entityser::Check;
using entityser::U;
using entityser::Scalar;
using transportrecords::count;
using transportrecords::Data;
struct Sample {
    U i;
    bool Flag(U bit) const { return (i>>bit)&1; }
    U Unit() const { return (i+2)%count+1; }
    U Link() const { return i%(count+1); }
    U Mode() const { return (i/7)%3; }
    U Slots(U list) const { return (i*17+list*11)%(count+1); }
    U Cargo(U list,U j) const { return (i+list*3+j)%count; }
    int Number(U j) const { return int(i*0x4193da9u + j*0x5731b31u); }
    Data At(U list,U j) const { return {i*419+list*29+j}; }
    U PointCount(U list) const { return (i+list*3)%7; }
    U ReservationCount() const { return i*7%13; }
    U Reservation(U j) const { return (i+3*j)%(count+1); }
    float F(U j) const { return Scalar((i<<4)+j); }
};
} // namespace transportser
