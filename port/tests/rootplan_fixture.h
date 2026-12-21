#pragma once
#include "simarmy_fixture.h"

namespace rootplan {
using simarmy::U;
using simarmy::Require;

struct Sample {
    U i;
    U Mode() const { return i%6; }
    U Phase() const { return i&8 ? 1 : i&16 ? 0 : i*0x9e3779b9u; }
    U Type() const { return i%39; }
    U Result() const { return i*0x96a0bd19u; }
    U Size() const { return i%7; }
    U Command(U k) const { return (i+k*2)%3; }
    bool Attached() const { return i&32; }
    bool Waiting() const { return Attached() && (i&64); }
    U Delay() const { return i%9; }
    bool Resume() const { return Attached() && Phase()==1 && !Waiting(); }
};
} // namespace rootplan
