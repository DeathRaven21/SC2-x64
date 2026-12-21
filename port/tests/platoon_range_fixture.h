#pragma once
#include "attack_path_fixture.h"

namespace atRange {
using namespace porder;
struct Case {
    U n;
    attackPath::Case Map() const { return {int(n%56)}; }
    U Count() const { return 1+n%4; }
    U Squad(U j) const { return n%7<2?1:1+(j+n/7)%(n%5==0?4:2); }
    bool Dead(U j) const { return j && !((n+j)%13); }
    bool Weapon(U j) const { return (n+5*j)%11; }
    bool Enabled(U j) const { return (n+j)%6; }
    bool Allowed(U j) const { return (n*7+j)%17; }
    bool Group(U j) const { return (n+7*j)%5<3; }
    bool Strict() const { return n%3!=0; }
    U Layer() const { return n%5?1:16; }
    U Mask(U j) const { return n%9?17:1u<<(j%4); }
    float Range(U j) const { return float(35+((n*7+11*j)%5)*5); }
    float Limit() const { return n%8==0?0.f:n%8==1?-5.f:n%8==2?10.f:45.f; }
    float Formation(U j) const { return float((n+7*j)%35); }
    U Seed() const { return n*3373+122; }
    Point Position(U j) const {
        return {32.f+float((n+j)%7),float((j+n)%12),32.f+float((n+2*j)%7)};
    }
    Point Goal() const {
        return (n%9)?Point{float((n*13)%120),float(n%60)-7.5f,float((n*37)%120)}:Position(0);
    }
};
template<class Driver> int Cases(int n) {
    for (int j=0;j<n;++j) {
        Value(j);
        Case trial{U(j/3)};
        Driver d(trial);
        d.Issue(j%3,trial);
        d.Report();
        d.Close();
        std::puts("");
    }
    return 0;
}
} // namespace atRange
