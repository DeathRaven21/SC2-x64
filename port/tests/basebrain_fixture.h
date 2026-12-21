#pragma once
#include "simarmy_fixture.h"

namespace basebrain {
using simarmy::U;
using simarmy::Require;
struct Case {
    U i;
    U Mode() const { return i%4; } // Army, owned brain, registered brain, replacement.
    bool BaseFirst() const { return Mode()>=2 && (i&4); }
    bool StrategyFirst() const { return i&8; }
    bool Wait(U n) const { return (i&16) && n==(i/32)%3; }
    U Index() const { return i%8; }
    U UnitJob() const { return (i/3)%3; }
    U Delay() const { return i%19+8; }
    std::string Name() const { return "base-"+simarmy::Name(i); }
    int Priority(U item) const { return int(i)*11+(item==1?7:(item==2?5:-8)); }
    U Kind(U n) const { return n==0?2:(n==1?1:3); }
    void Show(U n,U next,U first,U top) const {
        Require(next==2-Wait(n) && first==U(Priority(1)) && top==1);
        std::printf(" %u/%u/%u",n,next,first);
    }
};
} // namespace basebrain