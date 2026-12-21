#pragma once
#include "simarmy_fixture.h"

namespace conditionitem {
using simarmy::Require;
using simarmy::U;
struct Entry {
    U i;
    bool Linked() const { return i%3!=0; }
    bool Result() const { return i&1; }
    bool Demand() const { return i&4; }
    int Type() const { return int(i%69); }
    int Rule() const { return int((i*7+5)%69); }
    int Ordinal() const { return int(3+(i*151)%413); }
    std::string Text(U k) const { return (i+k)%11?simarmy::Name(i*7+k):""; }
    unsigned Count() const { return (i*7)%19; }
    unsigned Pick(U n) const { return (n*11+i)%3; }
};
} // namespace conditionitem
