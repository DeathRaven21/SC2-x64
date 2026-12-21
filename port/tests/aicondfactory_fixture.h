#pragma once
#include "skirmdemand_fixture.h"

namespace aicondfactory {
using demand::U;
struct Sample {
    U n;
    bool Builder() const { return n%11!=0; }
    bool Dead() const { return n%7==0; }
    bool Engineer() const { return n%5!=0; }
    bool HasTemplate() const { return n%13!=0; }
    U Faction() const { return (n/3)%3; }
    bool Active(U i) const { return ((n+i)/2)%2; }
    const char* Upgrade() const {
        constexpr const char* names[]{"detect","missing","LONG-AIR-UPGRADE-NAME","DETECT","aura","dEtEcT"};
        return names[n%6];
    }
    const char* Id(U f) const { return f==0 ? "uu01":f==1 ? "uc02":"ul03"; }
    float Credit(U manager,U r) const { return float((n*3+manager*5+r*7)%17)*.375f; }
    float Demand(U r) const { return float((n*2+r*3)%7); }
    float Production(U r) const { return float((n*11+r*7)%48); }
    float Threshold() const { return float(int((n/7)%12)-1)*.375f; }
};
inline constexpr const char* upgrades[]{"Detect","long-air-upgrade-name","detect","Aura"};
template<class T> int Cases(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):256;
    for (U i=0;i<count;++i) {
        Sample s{i};
        T d(s);
        for (U kind:{45,47,53,54})
            std::putchar(d.CheckRule(kind,s) ? '1':'0');
        std::printf(" %s\n",d.trace.c_str());
    }
    return 0;
}
} // namespace aicondfactory
