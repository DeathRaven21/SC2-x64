#pragma once
#include "recon_target_fixture.h"

namespace surfacePower {
using namespace porder;
struct Plan {
    U n;
    static const char* Name(U j) {
        const char* powers[]{"triarmorhalfspeed","speedoverdrive","deploy"};
        return powers[j];
    }
    bool Pair() const { return n%3!=0; }
    bool Far() const { return n%6>=3; }
    bool Active(U j) const { return (n+j)%2; }
    bool Ready(U unit,U j) const { return (unit+n+j*3)%7!=4; }
    bool Enemy() const { return n%7!=5; }
    bool Base() const { return n%5!=1; }
    int Action() const { return n%5==0?3:-1; }
    bool Attacked() const { return n%5==2; }
    float Cost() const {
        constexpr float amounts[]{0,29.25f,29.5f,58.5f,59,117,118};
        return amounts[n/5%7];
    }
    float AbilityTime() const { return n%4==2?5.f:4.75f; }
    Point Goal() const { return {n%3?250.f:30.f,1,8}; }
    Point Position(U i) const { return {i?(Far()?226.f:16.f):8.f,1,8}; }
    reconTarget::Scene Scene() const { return {n*4}; }
};
template<class Driver> int Cases(unsigned count) {
    for (U i=0;i<count;++i) {
        Plan t{i};
        Driver d(t);
        Value(i);
        d.RunTask(t);
        d.Close();
        std::puts("");
    }
    return 0;
}
} // namespace surfacePower
