#pragma once
#include "simarmy_fixture.h"

namespace squadser {
using simarmy::U;
using simarmy::Require;

struct Sample {
    U i;
    U Count() const { return i%14; }
    U Size(U k) const { return (i+3*k)%5; }
    U Class(U k) const { return (i+k)%6; }
    U Priorities(U k) const { return (i/2+k)%4; }
    U Bit(U k,U j) const { return (i*41+k*11+j*7)%183; }
    std::string Formation(U k) const { return (i+k)%9 ? simarmy::Name(i*5+k):""; }
};
} // namespace squadser
