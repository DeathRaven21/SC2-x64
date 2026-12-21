#pragma once
#include "recon_target_fixture.h"

namespace shieldSilo {
using namespace porder;
struct Case {
    U i;
    reconTarget::Scene Scene() const { return {4*i}; }
    bool Armed() const { return i%19!=1; }
    bool Destroyed() const { return i%41==3; }
    bool Busy() const { return !Full() && i%11==0; }
    bool Full() const { return i%4<3; }
    bool Rush() const { return i%13==0; }
    bool Allowed() const { return i%17!=0; }
    float Cost(bool mass) const {
        int step=mass?i%5:i%7;
        return step<=2?40.f:(step==3?100.f:110.f);
    }
    float Range() const { return i%23?100.f:12.f; }
    int Complete() const { return i%5==0?2:i%7==0?3:4; }
    int Friendly() const {
        constexpr int strengths[]{-40,-31,-30,-32,0,-60,5};
        return strengths[(i/3)%7];
    }
    int Economy(int cell) const {
        if (i%37==1) return 0;
        if (cell==0) return i%11==2?1:60;
        return i%3?0:30;
    }
    bool Blocked() const { return i%29==1; }
};
template<class Driver> int Cases(int count) {
    for (int j=0;j<count;++j) {
        Value(j);
        Driver d(Case{U(j)});
        if (d.Step()==0) d.Step();
        d.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace shieldSilo
