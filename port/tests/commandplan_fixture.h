#pragma once
#include "rootplan_fixture.h"

namespace commandplan {
using simarmy::U;
using simarmy::Require;

struct Case {
    U i;
    U kinds=3;
    U Kind() const { return i%kinds; }
    // Cover all child types, stage orders and direct/indirect loads before
    // advancing to the next forwarding thunk.
    U Body() const { return i/48%4; }
    bool Direct() const { return i&4; }
    unsigned Version(unsigned current) const { return Direct() ? (i/7)%(current+1):current; }
    bool StageFirst() const { return i&8; }
    U Unit(U n) const { return (i/3+(i>>(n+3))+2*n)%3; }
    float Scalar() const { return (int(i%39)-12)*1.875f; }
    bool Flag(U bit) const { return (i>>bit)&1; }
    std::string Id(U n) const { return i%11==n ? "" : simarmy::Name(i+11*n); }
    rootplan::Sample Parent() const { return {(i|32u)&~8u}; }
};
} // namespace commandplan
