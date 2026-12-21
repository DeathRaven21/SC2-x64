#pragma once
#include "strategybudget_fixture.h"

namespace strategyres {
using simarmy::U;
using simarmy::Require;
using strategybudget::Bits;
using strategybudget::Sample;
struct Plan {
    U i;
    bool HasSim() const { return i%5!=0; }
    U Count() const { return i%4; }
    U Reservations() const { return (i*5)%9; }
    U Id(U j) const { return j%2 ? 0xffffffffu-7*j: 13*j; }
    U Factories() const { return (i+2)%5; }
    U Producers() const { return i%5; }
    U Actor(U set,U n) const { return (i+set*3+n)%4; }
    Sample Budget(U key) const { return {i+key*7}; }
    Sample Entry(U j) const { return {i+17*j}; }
};
} // namespace strategyres
