#pragma once
#include "cmdr_fixture.h"

namespace power {
using namespace porder;
constexpr unsigned Slots=12;
struct Case {
    int n;
    int Kind() const { return n%5; }
    int Mode() const { return n/60; }
    unsigned Count() const { return unsigned(n/5)%Slots; }
    const char* Name() const {
        switch (Kind()) {
        case 0: case 1: return "uix0115";
        case 2: return "ucx0103";
        case 3: return "ucx0104d1";
        default: return "UIX0115";
        }
    }
    bool Active() const { return Kind()==1; }
    bool Enabled(int k) const { return Mode()!=4 || k==2; }
    float Cost() const {
        switch (Mode()) {
        case 1: return 117.f;
        case 2: return 117.5f;
        case 3: return 100.f;
        default: return 0.f;
        }
    }
    const char* Ability(int k) const {
        if (Mode()==5 && k!=1) return "other";
        switch (k) {
        case 0:return "pullinsmash";
        case 1:return "bombbouncercharge";
        case 2:return "bombbouncermegablast";
        default:return "stealthfield";
        }
    }
    Point Center() const { return {128,0,128}; }
    Point Spot(unsigned i) const {
        return {128.f+float(i)+(Mode()==10?26.f:0.f),0,128.f+float(i%3)};
    }
};

template<class Driver> int Cases(int n) {
    for (int j=0;j<n;++j) {
        Value(j);
        Case s{j};
        Driver d(s);
        d.RunUses(s);
        d.Close();
        std::puts("");
    }
    return 0;
}
} // namespace power
