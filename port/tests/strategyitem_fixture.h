#pragma once
#include "simarmy_fixture.h"

namespace strategyitem {
using simarmy::U;
using simarmy::Require;
struct Plan {
    U i;
    U Mode() const { return i%6; }
    U Count() const { return (i*3)%13; }
    U Width(U n) const { return (i+n*5)%17; }
    U Value(U n,U k) const { return (n+k)%5==0 ? ~k: (i*23+n*7+k)%13; }
    std::string Name() const { return Count()?simarmy::Name(i):"No conditions at this skirmish base"; }
    std::string Base() const { return simarmy::Name(i*17)+std::string("\0x",2); }
    int Priority() const { return 17*int(i)-967; }
    bool Valid() const { return i&4; }
    bool Shared() const { return i&8; }
    int Instances() const { return int(i%7)-2; }
    int Starts() const { return int(i)*13-724; }
    bool Brain() const { return i%5!=0; }
    bool Spec() const { return i%7!=0; }
};
} // namespace strategyitem
