#pragma once
#include "platoon_order_fixture.h"

namespace pability {
using namespace porder;
struct Scenario {
    int n;
    Trial Seed() const { return Trial{13*(n%4)}; }
    int Members() const { return n%17 ? N-1:0; }
    const char* Id() const { return n%2 ? "Overcharge":"Commander_LongRange_Ability"; }
    int Kind() const { return n%4; }
    int Tick() const { return 51+n%11; }
    int State(int i) const { return (n/4+i)%4; }
    bool Dead(int i) const { return (n+3*i)%19==2; }
    bool Enabled(int i) const { return (n*3+i)%11!=1; }
    bool Missing(int i) const { return (n*5+i)%7==4; }
    bool HasQueue(int i) const { return (n*5+i)%9!=2 && n%23!=16; }
    int Activation(int i) const { return (n+i*7)%5==0?50:-1; }
    int Cooldown(int i) const { return (n+i*7)%5==1?50:-1; }
    bool Active(int i) const { return (n+7*i)%4<2; }
    bool Toggle() const { return n%3==0; }
    Point Goal() const { return {float(n%13)+.25f,-7.f,float(n%11)+.5f}; }
};
template<class Driver> int Cases(int count) {
    for (int t=0;t<count;++t) {
        Scenario s{t/3};
        Value(t);
        {
            Driver d(s);
            d.Issue(t%3,s);
        }
        if (t%3==0) {
            for (int toggle:{3,4}) {
                Driver d(s);
                d.Issue(toggle,s);
            }
        }
        std::puts("");
    }
    return 0;
}
} // namespace pability
