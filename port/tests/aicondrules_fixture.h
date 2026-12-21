#pragma once
#include <cstdio>
#include <cstdlib>

namespace aicondrules {
using U=unsigned;
struct Trial {
    U n;
    bool HasUnit() const { return n%4!=0; }
    bool Alive() const { return n%5!=0; }
    bool Flag(U i) const { return ((n>>i)&1)!=0; }
    bool Category() const { return n%9!=3; }
    bool Hit() const { return n%11!=1; }
    int Integer() const {
        constexpr int values[]{0,1,2,3,-2,4,-1,0x70000000,6,7,8};
        return values[n%11];
    }
    float Threshold() const {
        constexpr float values[]{-1.f,0.f,.25f,1.f,1.5f,3.5f,2.f,5.f,3.f,8.f,12.f,.9f,1.9f};
        return values[n%13];
    }
    float Energy() const { return float(n%8)*.5f; }
    float Mass() const { return float(n%6)*1.5f; }
    float EnergyFactor() const { return Flag(1) ? .5f:2.f; }
    float MassFactor() const { return Flag(2) ? 1.25f:.25f; }
    int Ticks() const { return int(10u*unsigned(Integer())+n%3-1); }
    float Cap() const { return float(n%5); }
    float Used() const { return float(n%4); }
    int Faction() const { return int(n%3); }
    int Difficulty() const { return int(n%6); }
};
template<class Driver>
int Cases(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):256;
    Driver d;
    for (U n=0;n<count;++n) {
        Trial t{n};
        d.Prepare(t);
        for (int kind:{0,1,2,3,4,5,11,12,14,15,19,20,29,43,44,46,57,58,59,60,61,62,63,64,65,66,67,68,-1})
            std::putchar(d.Evaluate(kind,t) ? '1':'0');
        std::putchar('\n');
    }
    return 0;
}
} // namespace aicondrules
