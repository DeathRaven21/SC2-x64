#pragma once
#include <cstdio>
#include <cstdlib>

namespace aicondbase {
using U=unsigned;
struct Trial {
    U n;
    bool Bit(U i) const { return ((n>>i)&1)!=0; }
    int Integer() const { return int(n%9)-1; }
    float Threshold() const {
        constexpr float values[]{-1,0,.5f,1,1.5f,2,4,7.5f,8,9,11,13,25,30};
        return values[n%14];
    }
    int Engineers() const { return int(n%4); }
    int Limit() const { return int(n%5); }
    U Points() const { return n%6; }
    U Built() const { return n%3; }
    U Allied() const { return (n/3)%3; }
    U Factories() const { return (n/2)%6; }
    bool Dead(U j) const { return (n+j)%7==0; }
    bool Includes(U list,U j) const { return (n+list*3+j)%5<2+list; }
    const char* Key() const {
        constexpr const char* keys[]{"Slush","Defense","ESKIRMISHRES_All","AirUnits","LandUnits"};
        return keys[n%5];
    }
    const char* Ids() const {
        constexpr const char* ids[]{"","alpha","Beta","alpha beta","alpha_b,alpha",
            "  alpha\tb::a! ","b alpha b b","alpha;extraLongUnitIdentifier.alpha",
            "a--a/b?b b","extraLongUnitIdentifier","ALPHA"," alpha\r\nb!alpha"};
        return ids[n%12];
    }
    bool Storage(int k) const { return k>=7 && k<=10; }
    const char* Base(int k) const { return Storage(k) && Bit(3) ? "absent":"initial"; }
    const char* Name(int k) const { return Storage(k) ? Key():k==24 ? "unit":Ids(); }
    float Stored(U j,U r,U k) const { return float((n+11*j+7*r+5*k)%17)*.25f; }
    float Demand(U r) const { return float((n+r)%3); }
    float Production(U r) const { return float((n*3+5*r)%17); }
};
template<class Driver>
int Cases(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):168;
    for (U n=0;n<count;++n) {
        Trial trial{n};
        Driver d(trial);
        for (int k:{7,8,9,10,16,17,18,24,25,26,27,28,30,36,55,56})
            std::putchar(d.CheckRule(k) ? '1':'0');
        std::putchar('\n');
    }
    return 0;
}
} // namespace aicondbase
