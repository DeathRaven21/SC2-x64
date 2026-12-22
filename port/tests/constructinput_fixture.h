#pragma once
#include "constructorder_fixture.h"

namespace worldselect {
struct BuildInputPlan : OrderPlan {
    explicit BuildInputPlan(U seed):OrderPlan{seed} {}
    U Code() const { return n%13==7?3:1; }
    U Mods() const { return ((n/7)%4) | (((n/17)%2)<<9); }
    U Event() const { return n%5==1?5:16; }
    U ButtonCode() const {
        constexpr U buttons[]{2,4,4,14,3,2,14};
        return buttons[n%7];
    }
    bool Pad() const { return n%3!=1; }
    bool Storage() const { return n%37==1; }
    U Count() const { return ButtonCode()==4 ? 3+n%4 : 0; }
    bool Other(U i) const { return (i+n)%4==2; }
    U Type(U i) const { return (i+n)%7==0?2:9+(i&1); }
    U Amount(U i) const { return (n+3*i)%4; }
    Plan Setup() const {
        auto p=OrderPlan::Setup();
        if (Storage()) p.units[0].category=5;
        return p;
    }
};
} // namespace worldselect
