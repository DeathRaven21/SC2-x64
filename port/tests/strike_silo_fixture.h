#pragma once
#include "cmdr_fixture.h"

namespace strikeSilo {
using namespace porder;
struct Case {
    U n;
    bool Base() const { return n%43!=0; }
    bool Merge() const { return n%11==3; }
    bool Spotted() const { return (n/3)%2; }
    bool Rush() const { return n%17==2; }
    bool Empty() const { return n%27==5; }
    bool Mixed() const { return n%4!=0; }
    bool Alive(int j) const { return !j || !Mixed() || (n+j)%13!=3; }
    bool Busy(int j) const { return Mixed() && (n+3*j)%11==1; }
    bool Allowed(int j) const { return !Mixed() || (n+7*j)%9!=1; }
    int Ammo(int j) const { return !Mixed() || (n+3*j)%5>1?2:0; }
    int AntiAmmo(int j) const { return (n+j)%4; }
    bool Missing(int j) const { return Mixed() && (n+7*j)%19==1; }
    bool Defensive(int j,int k) const { return !k && (n+j)%3==2; }
    bool Offensive(int j,int k) const { return k || (n+j)%7==1; }
    float Cost(int j,int k,U r) const {
        if (n%29==7) return 0;
        if (n%13==5) return r==n%2?100.f:0.f;
        return float((n+7*j+13*k+3*r)%23+12);
    }
    float Local(U r) const { return n%13==5?0.f:float((n+37*r)%90); }
    float Range() const { return n%7==5?16.f:112.f; }
    Point Start() const { return {68,4,58}; }
    Point Target() const { return n%9==3?Point{87,3,90}:Point{14,2,14}; }
    float StructureMass() const { return n%9==1?0.f:n%7==2?55.f:200.f; }
    bool Blocked() const { return n%23==11; }
    bool Incomplete() const { return n%19==13; }
    int Economy(unsigned i) const {
        if (Empty()) return 0;
        if (i==0) return n%11==1?1:12;
        if (n%5==2) return int((n+3*i)%13);
        return i==10 && n%3==0?18:0;
    }
    int Friendly() const { return n%13==3?-2:2; }
    bool Matches(const char* name) const {
        if (!std::strcmp(name,"STRUCTURE")) { std::printf("S");return true; }
        if (!std::strcmp(name,"STRATEGIC ANTIMISSILE")) { std::printf("A");return n%6==4; }
        if (!std::strcmp(name,"STRATEGIC MISSILEREDIRECTOR")) { std::printf("R");return n%11==6; }
        std::abort();
    }
};
template<class Driver> int Cases(int n) {
    for (int i=0;i<n;++i) {
        Value(i);
        Driver d(Case{U(i)});
        if (d.Step()==0) d.Step();
        d.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace strikeSilo
