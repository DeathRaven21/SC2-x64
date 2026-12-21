#pragma once
#include "skirmres_fixture.h"
#include <string>

namespace demand {
using namespace skirmres;
constexpr unsigned Count=6;
constexpr U Ordinals[Count]={55,7,63,111,93,0};
constexpr const char* Names[Count]={"unit0","unit1","unit2","unit3","unit4","unit5"};
struct Trial {
    U i;
    U Buildable() const { return i%17==0 ? 0u : 0x3fu&~(1u<<(i%9)); }
    U Allowed() const { return i%2 ? 0x3fu : 0x37u; }
    U Excluded() const { return i%13==0 ? 0x3fu : 1u<<((i+2)%12); }
    float Energy(U j) const {
        if (i%7==2) return 200.f+50.f*j;
        return (i%3==1 && j==3) ? 830.f : float(i%5+3)*j*7.25f;
    }
    float Mass(U j) const {
        if (i%7==3) return 500.f+50.25f*j;
        return (i%3==2 && j==2) ? 491.f : float(i%4+1)*j*2.925f;
    }
    float Time(U j) const { return float((i+3*j)%23)*.731f; }
    float Speed(U j) const { return i%29==0 ? 0.f:float((i+j)%7+1)*.875f; }
    float ScaleM(U j) const { return float((i+3*j)%13)*.321f; }
    float ScaleE(U j) const { return float((i+4*j)%19)*.213f; }
    float ProductionE(U j) const { return float((i*3+j)%17)*7.19f; }
    float ProductionM(U j) const { return float((i*4+j)%13)*.849f; }
    float Cooldown(U j) const { return float(int((i+j)%9)-2)*.375f; }
    float Conversion(U j) const { return 2.713f*float(1+(i+j)%17); }
    float Boost() const { return i%2 ? 1.f:0.f; }
    float Factor() const { return .217f*float(i%4); }
    U AbilityCount(U j) const { return (i+j)%3; }
    U Ability(U j,U k) const { return (i+j+k)%2; }
};

template<class T> int Cases(int argc,char** argv) {
    int n=argc>1 ? std::atoi(argv[1]):256;
    for (int i=0;i<n;++i) {
        Trial trial{U(i)};
        T f(trial);
        f.Estimate(trial);
        f.Show();
        for (U j:{2,0,1,0}) { f.Add(j); f.Show(); }
        for (U j:{0,0,2,1}) { f.Remove(j); f.Show(); }
        std::printf("%s\n",f.trace.c_str());
    }
    return 0;
}
} // namespace demand
