#pragma once
#include "cmdr_fixture.h"

namespace structureAct {
using namespace porder;
struct Case {
    U n;
    U Kind() const { return n%4; }
    U Id() const {
        constexpr U choices[]{30,34,33,35};
        return choices[Kind()];
    }
    U Mode() const { return n/4; }
    U Phase() const { return Mode()%29==5; }
    bool Dead() const { return Mode()%31==7; }
    bool HasBase() const { return Mode()%23!=9; }
    bool Enabled(int j) const { return (Mode()+5*j)%7; }
    bool Active(int j) const { return (Mode()+2*j)%9==3; }
    U Cooldown(int j) const { return (Mode()+3*j)%13==1?3073u:~0u; }
    U State(int j) const { return (Mode()+3*j)%11==3?2:0; }
    int Inner() const { return Mode()%4==1?6:Mode()%4==3?-1:0; }
    int Outer() const { return Mode()%4==0 || Mode()%4==1?7:0; }
    float Duration() const { return Mode()%3==1 ?.28f:Mode()%3==2 ?5.f:1.125f; }
    const char* Script() const {
        if (Mode()%5==2) return "actor={checks=0}";
        if (Mode()%5==3) return "actor={checks=0,ShieldIsOn=function(self) self.checks=self.checks+1 return 0 end}";
        return "actor={checks=0,ShieldIsOn=function(self) self.checks=self.checks+1 return false end}";
    }
    float Local(int resource) const {
        if (!resource) {
            constexpr float energy[]{18000,18001,50000,50001,90000,12000,90000};
            return energy[Mode()%7]-100.f;
        }
        constexpr float mass[]{9000,10000,10001,89999,90000,99999,9999};
        return mass[(Mode()/7)%7]-100.f;
    }
    const char* Ability(int j) const {
        if ((Mode()+j*3)%17==1) return "unused";
        switch (Kind()) {
        case 0: return j?"magnetpush":"magnet";
        case 1: return j?"other":"rechargeshield";
        case 2: return j?"convertenergyid":"convertenergy";
        default: return j?"other":"radaroverdrivexp";
        }
    }
    float SourceCost() const {
        constexpr float costs[]{99.f,100.f,101.f,20000.f,5.f};
        if (Kind()==0 && Mode()%3!=2) return Local(0)+(Mode()%3?100.f:99.f);
        return costs[Mode()%5];
    }
};
template<class Driver> int Cases(int count) {
    for (int i=0;i<count;++i) {
        Value(i);
        Driver d(Case{U(i)});
        d.Tick();
        d.Close();
        std::puts("");
    }
    return 0;
}
} // namespace structureAct
