#pragma once
#include "reconkey_fixture.h"

namespace recondb {
using simarmy::U;
using simarmy::Require;

struct Sample : reconkey::Sample {
    explicit Sample(U n):reconkey::Sample{n} {}
    bool ArmyFrame() const { return i%3==0; }
    bool Direct() const { return i%3==2; }
    int Version() const { return Direct() ? int((i/3)%4)-1:1; }
    bool Fog() const { return i&1; }
    bool HasInfluence() const { return i&2; }
    bool HasMap() const { return !(i&4); }
    bool ExtraFields() const { return i&8; }
    U Bit(U k) const { return (i*17+53*k)%191; }
    U Grid(U k) const { return HasMap() ? (i/5+k*3)%4:0; }
    U Step(U id) const { return 1u<<(id-1); }
};
} // namespace recondb
