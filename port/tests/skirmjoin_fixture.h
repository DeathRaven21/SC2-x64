#pragma once
#include "skirmidle_fixture.h"

namespace skirmjoin {
using skirmres::Bits;
using skirmres::U;
using skirmres::Value;
constexpr U Count=4;
struct Deposit { int x,z,x1,z1,type; };
constexpr Deposit points[]{{10,10,13,13,1},{11,11,14,14,1},{15,15,16,16,1}};
struct Trial : skirmidle::Trial {
    const char* Name(U j) const {
        constexpr const char* commanders[]{"uul0001","ucl0001","uil0001","uum0001","ucm0001","uim0001","UUL0001","misc"};
        constexpr const char* engineers[]{"uul0002","ucl0002","uil0002"};
        constexpr const char* factories[]{"uub0001","ucb0011","uib0002"};
        if (j==0) return commanders[i%8];
        if (j==1) return engineers[i%3];
        if (j==2) return factories[i%3];
        return i%5==0 ? commanders[i%8]:"mass";
    }
    U State(U j) const { return (i+3*j)%13; }
    bool Structure(U j) const { return j==3 || (j!=2 && i%7==j); }
    bool Extractor(U j) const { return j==3 && i%5!=0; }
    float X(U j) const { return j==3 ? (i%4==0 ? 17.f:12.f) : 12.f+float((i+2*j)%5); }
    float Z(U) const { return 12.f; }
    float Radius() const { return float(i%6); }
    bool Redirect() const { return (i&1)!=0; }
    int Limit() const { return int((i/3)%3); }
};
template<class F>
int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):192;
    for (U i=0;i<n;++i) {
        Trial t{{i}};
        F f(t);
        for (U j=0;j<Count;++j) {
            f.Complete(j);
            f.Counts();
            f.Dump();
        }
        f.Extra(i%2);
        f.Counts();
        f.Dump();
        f.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace skirmjoin
