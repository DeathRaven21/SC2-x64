#pragma once
#include "simarmy_fixture.h"

namespace aiglobal {
using simarmy::U;
using simarmy::Require;
struct Sample {
    U k;
    U Mode() const { return k%4; }
    U Count(U n) const { return ((k+19*n)*(n+3))%17; }
    U Waiting() const { return k%5; }
    U Index(U n) const { return ((k+7)*(17+n)+n*n+3*n)%6; }
    U Army(U n) const { return (k+n*2)%3; }
    bool Flag(U n) const { return (k>>(n%9))&1; }
    int Number(U n) const { return int(0x80000000u+(n+1)*0x15f9c137u+k*311); }
    float Axis(U n) const { return float(int((k*131+n*53)%4093)-2047)*0.03125f; }
    template<class P> void Point(P& v,U n,bool read) const {
        if (read) Require(v.x==Axis(n) && v.y==Axis(n+1) && v.z==Axis(n+2));
        else v={Axis(n),Axis(n+1),Axis(n+2)};
    }
};
} // namespace aiglobal