#pragma once
#include "skirmres_fixture.h"
#include <string>

namespace skirmtemplate {
using skirmres::U;
using skirmres::Bits;
using skirmres::Value;
constexpr U N=18;
constexpr const char* baseId="Initial-Long-Name";
constexpr const char* path="AI\\Preset-Long-Name";
constexpr const char* groups[]{"land","air","naval","Air","defensive priority group"};
constexpr const char* types[]{"ResearchStation","researchstation","MassExtractor","Unknown"};
struct Trial {
    U i;
    bool Found() const { return i%17!=1; }
    bool Repeat() const { return i%9==0; }
    bool Research() const { return i%3!=0; }
    bool Startup(U pass) const { return (i+pass)%2==0; }
    bool List() const { return i%7==3; }
    unsigned Seed() const { return 5701u+7311*i; }
    int Difficulty() const { return int(i%5)-1; }
    int Limit() const { return int(i%10)-2; }
    float Target() const { return .125f*(i%13); }
    U Count() const { return i%6; }
    unsigned TargetCount() const { return i%3; }
    bool Allowed(U j) const { return (i>>j)&1; }
    std::string Name(U j) const { return (j%3 ? "Item":"Item-Long-Debug-Name-")+std::to_string(j); }
    std::string Key(U j) const { return "key"+std::to_string(N-j); }
    int Required(U j) const { return int((i+j*3)%5)-2; }
    int Priority(U j) const { return int((i+j*5)%11)-2; }
    bool IsStartup(U j) const { return j%2==0; }
    U Conditions(U j) const { return (i+j)%4; }
    U Kinds(U j) const { return (i+7*j)%6; }
    const char* KeyGroup(U j,U k) const { return groups[(j+3*k)%5]; }
    const char* Shared(U j) const { return (j+i)%3 ? "shared":""; }
    int Instances(U j) const { return int((i+j*7)%5)-1; }
    int SharedCount() const { return i%5; }
    const char* Build(U j) const { return types[j%4]; }
};
template<class Driver>
int Cases(int argc,char** argv) {
    U count=argc>1 ? std::atoi(argv[1]):128;
    for (U i=0;i<count;++i) {
        Trial t{i};
        Driver d(t);
        d.Apply(t.Startup(0));
        if (t.Repeat()) d.Apply(t.Startup(1));
        d.ShowBase();
        for (U j=0;j<3;++j) d.ShowManager(j);
        std::puts("");
    }
    return 0;
}
} // namespace skirmtemplate
