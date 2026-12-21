#pragma once
#include "simarmy_fixture.h"
#include <cstring>
#include <map>

namespace strategybudget {
using simarmy::U;
using simarmy::Require;
inline U Bits(float v) {
    U u;
    std::memcpy(&u,&v,4);
    return u;
}
struct Sample {
    U i;
    U Resource() const { return i%3; }
    U Reservation() const { return (i+2)%10; }
    U Length(U n) const { return (i*3+5*n)%11; }
    U Links() const { return i%4; }
    U Pick(U n) const { return (i+(n&1))%3; }
    float Value(U n) const {
        U u=(19*i+13*n)%1021;
        if (u%29==0) return -0.f;
        return (float(u)-317.f)/16.f;
    }
    std::map<int,U> Map(U n) const {
        std::map<int,U> out;
        for (U k=0;k<Length(n);++k) out.emplace(int((i+7*k)%10),Bits(Value(n*11+k)));
        return out;
    }
};
} // namespace strategybudget
