#pragma once
#include "carrierbuild_fixture.h"

namespace nucPlan {
using namespace porder;
struct Case {
    int n;
    int Mode() const { return n/8; }
    int Count() const {
        constexpr int sizes[]{0,1,9,10,11,19,20,21};
        return sizes[n%8];
    }
    float Cost() const {
        constexpr float costs[]{25.f,95.f,96.f,100.f,101.f,98.f};
        return costs[Mode()%6];
    }
    bool Busy() const { return Mode()%17==1; }
    bool Building() const { return Mode()%17==2; }
    bool Disabled() const { return Mode()%17==3; }
    bool Eligible() const { return Mode()%17!=4; }
    bool Dead() const { return n%61==1; }
    bool Base() const { return Mode()%11!=5; }
    bool Allowed() const { return Mode()%13!=3; }
    bool Marker() const { return Mode()%7!=1; }
    bool Rush() const { return Mode()%9==3; }
    float Radius() const { return n%2?100.f:5.f; }
    bool Blocked() const { return Mode()%13==4; }
    bool NoGround() const { return Mode()%13==5; }
    bool AirOnly() const { return Mode()%13==6; }
    int InitialPhase() const { return Mode()%23==0 ? 1:Mode()%43==2?3:0; }
    int Economy(int i) const {
        if (Mode()%12==2) return 0;
        if (i==0) return 20;
        if (i==2) return Mode()%3?5:200;
        if (i==10) return Mode()%5==1?40:0;
        return 0;
    }
    int Defense(int i) const { return i!=2?0:Mode()%5==0?3000:Mode()%5==3?20:1; }
    float Range() const { return Mode()%5==1?48.f:Mode()%5==2?5.f:120.f; }
    bool Capture() const { return n%29==4; }
};
template<class Driver> int Cases(int count) {
    for (int i=0;i<count;++i) {
        Value(i);
        Driver d(Case{i});
        for (int j=0;j<4;++j) {
            int phase=d.Step();
            if (phase<=0 || phase>2) break;
            if (phase==2) {
                d.Step();
                d.Unload();
                d.Step();
                break;
            }
        }
        d.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace nucPlan
