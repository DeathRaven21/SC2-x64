#pragma once
#include "neural_air_fixture.h"

namespace surfaceOrder {
using namespace porder;
struct Trial {
    U n;
    bool Naval() const { return n%2; }
    U Type() const { return Naval()?24:21; }
    U Action() const { return n/2%15; }
    U Index() const { return n/30; }
    reconTarget::Scene Scene() const { return {Index()}; }
    bool UsePlan() const { return Index()%3; }
    bool Engineer() const { return Index()%4<2; }
    float Range() const {
        constexpr float choices[]{22,44.875f,45,74.875f,75,105};
        return choices[Index()%6];
    }
    float Radius() const { return Index()%9==2?4.f:37.5f; }
    bool Change() const { return Index()%7==1; }
    U Mask(const char* filter,U sequence) const {
        return airOrder::TrialData{n}.OrdinalMask(filter,sequence);
    }
};

template<class Driver> int Cases(int count) {
    for (int i=0;i<count;++i) {
        Trial t{U(i)};
        std::printf("case %d ",i);
        Driver d(t);
        d.Begin();
        d.Acquire();
        d.Issue();
        d.Finish();
        d.Report();
        std::puts("");
    }
    return 0;
}
} // namespace surfaceOrder
