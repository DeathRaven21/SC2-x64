#pragma once
#include "platoon_cargo_fixture.h"

namespace ferryorder {
using namespace porder;
struct Scenario {
    int n;
    int Action() const { return n%4; }
    pcargo::Case Case() const { return {n/4}; }
    bool CarrierOnly() const { return n/4%3==1; }
    bool Air() const { return n/4%7==1; }
    bool Child(int i) const { return Action()==1 && (n/4+i)%5!=2; }
    int Parent(int i) const { return i==1 && CarrierOnly()?2:3+((n/4+i)%2); }
    bool Attach(int i) const { return Child(i) && (n/4+i)%4!=1; }
    Point Goal() const {
        auto p=Case().Goal();
        p.x+=.625f;
        p.z+=.25f;
        return p;
    }
};
struct Cells {
    std::uint8_t region[32*32]{},cost[32*32]{};
    explicit Cells(Scenario s) {
        for (int i=0;i<32*32;++i) {
            region[i]=(s.n/4)%7?1:255;
            cost[i]=(s.n/4)%7==2?255:1;
        }
        auto goal=s.Goal();
        if (s.n/4%2) cost[int(goal.z)*32+int(goal.x)]=255;
    }
};

template<class Driver> int Cases(int count) {
    for (int n=0;n<count;++n) {
        Scenario s{n};
        Driver driver(s);
        auto p=s.Goal();
        Value(n);
        driver.Issue(s.Action(),p);
        Value(Bits(p.x));Value(Bits(p.y));Value(Bits(p.z));
        driver.Report();
        std::puts("");
    }
    return 0;
}
} // namespace ferryorder
