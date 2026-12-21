#pragma once
#include "simarmy_fixture.h"

namespace armyser {
using simarmy::U;
using simarmy::Name;
using simarmy::Require;

struct Sample {
    U i;
    U Army() const { return i%9; }
    U Value(U n) const { return (n+i*6725+1154)*0x91bcaf97u; }
    U Path(U n) const { return Value(i&128 ? n : 1); }
    U Count() const { return i%4; }
    U Key(U n) const { return n*4+Army(); }
    std::string Argument() const { return i%7 ? Name(i+17):""; }
    float Cap() const { return (int(i%554)-38)*.25f; }
    bool Economy() const { return i&1; }
    bool Stats() const { return i&2; }
    bool Influence() const { return i&4; }
    bool Queue() const { return i&8; }
    bool Dispatch() const { return Queue() && (i&16); }
};
} // namespace armyser
