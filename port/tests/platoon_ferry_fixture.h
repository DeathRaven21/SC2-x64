#pragma once
#include "platoon_cargo_fixture.h"
#include "platoon_action_script.h"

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

inline U Beacon(Scenario s,U i) { return (s.n/4+i*3)%N; }
inline std::string ScriptCall(int op,Scenario s) {
    auto v=s.Goal();
    auto goal="{"+std::to_string(v.x)+","+std::to_string(v.y)+","+std::to_string(v.z)+"}";
    std::string cat=s.n/4%2 ? "all":"odd";
    auto kind=platoonactions::ClassName(s.n/4%7);
    auto last=kind.empty() ? "":","+kind;
    switch (op) {
    case 0: return "p0:FerryToLocation("+goal+")";
    case 1: return "p0:UnloadUnitsAtLocation("+cat+","+goal+")";
    case 2: return "p0:UnloadAllAtLocation("+goal+")";
    case 3: return "p0:UseFerryBeacon("+cat+",u4)";
    case 4: return "p0:LoadUnits("+cat+")";
    case 5: return "p0:UseTeleporter(u4"+last+")";
    default:return "p0:Teleport("+goal+last+")";
    }
}

template<class Driver> int Cases(int count) {
    for (int n=0;n<count;++n) {
        Scenario s{n};
        Value(n);
        {
            Driver driver(s);
            auto p=s.Goal();
            driver.Issue(s.Action(),p);
            Value(Bits(p.x));Value(Bits(p.y));Value(Bits(p.z));
            driver.Report();
        }
        for (int op=s.Action();op<=6;op+=4) {
            Driver driver(s);
            driver.IssueScript(op,s);
            driver.Report();
        }
        std::puts("");
    }
    return 0;
}
} // namespace ferryorder
