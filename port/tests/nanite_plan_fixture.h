#pragma once
#include "recon_target_fixture.h"

namespace nanitePlan {
using namespace porder;
struct Case {
    U n;
    reconTarget::Scene Scene() const { return {4*n}; }
    bool Bound() const { return n%11!=3; }
    bool Marker() const { return n%3; }
    Point Rally() const { return n%13?Point{12,2,6}:Point{}; }
    float Radius() const { return n%7?24.f:4.f; }
    float Damage() const {
        constexpr float damage[]{100.f,33.3333f,25.f,80.f,150.f};
        return damage[(n/2)%5];
    }
    bool Holding() const { return n%7==1; }
    bool CanIssue() const { return n%13!=2; }
    bool Own(U i) const { return (n+3*i)%5!=2; }
    bool Included(U i) const { return (n+5*i)%7; }
    bool Flag(U i) const { return (n+i)%9==6; }
    bool Building(U i) const { return (n+i)%13==0; }
    bool Dead(U i) const { return (n+2*i)%17==1; }
    bool Attached(U i) const { return (n+3*i)%11==2; }
    float Health(U i) const {
        constexpr float values[]{0,70,85,95,100,99};
        return values[(n+i)%6];
    }
};
template<class Driver> int Cases(int n) {
    for (int i=0;i<n;++i) {
        Value(i);
        Driver d(Case{U(i)});
        if (d.Step()==50) {
            d.KillPrevious();
            d.Step();
        }
        d.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace nanitePlan
