#pragma once
#include "platoon_order_fixture.h"

namespace combatorder {
using namespace porder;
struct Scenario {
    int n;
    Trial Seed() const { return Trial{13*(n%4)}; } // Construct an empty platoon with and without formation and water.
    int Size() const { return n%13==4?0:n%8==3?1:N-1; }
    U Squad(int i) const { return n%3==0?1+(i&1):n%3==1?1+(i+n/3)%5:1; }
    U Kind() const { return n%7<2?6:1+n%5; }
    bool Clear() const { return n%3==0; }
    bool Dead(int i) const { return (n*7+i)%23==3; }
    bool Allows(int i) const { return (n*13+i*3)%17!=1; }
    float Range(int i) const { return (n+i)%3==0?2.f:50.f; }
};
template<class Driver> int Cases(int count) {
    for (int t=0;t<count;++t) {
        Scenario s{t/10};
        Driver d(s);
        Value(t);
        Point goal{float(s.n%15)+.25f,-30.f,float((s.n*7)%15)+.5f};
        d.Issue(t%10,goal,s);
        Value(Bits(goal.y));
        d.Report();
        std::puts("");
    }
    return 0;
}
} // namespace combatorder
