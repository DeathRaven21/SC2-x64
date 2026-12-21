#pragma once
#include "simarmy_fixture.h"

namespace strategybrain {
using simarmy::U;
using simarmy::Require;
struct Case {
    U i;
    U Mode() const { return i%4; }             // army, owned brain, existing brain, replacement
    bool Present() const { return i%13!=0; }
    bool Leader() const { return i&4; }
    bool Wait() const { return i&8; }
    bool Events() const { return i&16; }
    bool ConditionsFirst() const { return i&32; }
    U Index() const { return i%8; }
    U Tick() const { return 130+Index(); }
    U Delay() const { return i%11+3; }
    U Period() const { return 15+i%31; }
    U Targets() const { return i%27; }
    U Leaders() const { return i%160; }
    U Threat() const { return i%4; }
    void Check(U targets,U leaders,U threat,U waits,U events) const {
        Require(targets==Targets()+Leader() && leaders==Leaders()+Leader());
        Require(threat==Threat()+1 && waits==Delay()-2);
        Require(events==(Events()?Delay()-(Wait()?0:2):0));
        std::printf(" %u %u %u %u %u",targets,leaders,threat,waits,events);
    }
};
} // namespace strategybrain
