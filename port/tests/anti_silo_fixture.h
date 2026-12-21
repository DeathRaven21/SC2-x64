#pragma once
#include "cmdr_fixture.h"

namespace antiSilo {
using namespace porder;

struct Case {
    U i;
    bool Base() const { return i%11!=4; }
    bool Silo() const { return i%13!=2; }
    bool Dead() const { return i%17==1; }
    bool Allowed() const { return i%5!=1; }
    bool Busy() const { return i%7==5; }
    bool Other() const { return i%7==4; }
    bool Full() const { return i%3==1 && !Busy(); }
    float Seconds() const { return .125f*(1+(i*13)%93); }
    float Local(U r) const { return 10.f+float((i*(9+r))%110); }
    float Cost(U r) const {
        switch ((i/(1+3*r))%4) {
        case 0:return 0.f;
        case 1:return Local(r)+100.f;
        case 2:return Local(r)+100.25f;
        default:return 99.f;
        }
    }
};
template<class Driver> int Cases(int count) {
    for (int i=0;i<count;++i) {
        Case t{U(i)};
        Value(i);
        Driver d(t);
        d.RunCase();
        std::puts("");
    }
    return 0;
}
} // namespace antiSilo
