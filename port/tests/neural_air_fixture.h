#pragma once
#include "recon_target_fixture.h"

namespace airOrder {
using namespace porder;
struct TrialData {
    U n;
    reconTarget::Scene Scene() const { return {n/12}; }
    U Action() const { return n%12; }
    U Type() const { return n/4%17==0?21:22+(n/12)%2; }
    bool UsePlan() const { return n/24%3; }
    float Radius() const { return n/36%4?37.5f:4.f; }
    Point Origin() const { return {8,1,8}; }
    U OrdinalMask(const char* text,U index) const {
        if (index<3) return index==1?15:3u<<index;
        U code=17;
        for (;*text;++text) code=code*31+unsigned(*text);
        return ((code^n)&15u) | (n%7==1?15:0);
    }
};
constexpr char script[]="actor={clears=0, OnAttackerSetDesiredTarget=function(self,target) "
                        "if target==nil then self.clears=self.clears+1 end end}";
template<class Driver> int Cases(int count) {
    for (int i=0;i<count;++i) {
        TrialData t{U(i)};
        Driver d(t);
        std::printf("case %d\n",i);
        d.Begin();
        d.Acquire();
        d.Issue();
        d.Finish();
        d.Report();
        std::puts("");
    }
    return 0;
}
} // namespace airOrder
