#pragma once
#include "calltransser_fixture.h"

namespace teleportser {
using calltransser::Cases;
using calltransser::Check;
using calltransser::Component;
using calltransser::U;

struct Trial {
    U kind,mode,flags;
    bool heap;
    int elapsed,duration,x,z;
    explicit Trial(U n) : kind(n%3),mode(n/3%5),flags(n/3),heap(flags&1),
        elapsed(int(n*93%2007)-1121),duration(int(n*37%987)-201),
        x(std::int16_t(n*797)),z(std::int16_t(n*1517)) {}
    U Cell() const { return U(x&65535)|(U(z)<<16); }
};
} // namespace teleportser
