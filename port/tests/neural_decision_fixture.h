#pragma once
#include "neural_air_fixture.h"
#include <vector>

namespace decision {
using namespace porder;
struct Data {
    U n;
    enum class Role { Air,Land,Naval } role=Role::Air;
    bool Air() const { return role==Role::Air; }
    bool Naval() const { return role==Role::Naval; }
    bool Debug() const { return n%4==1; }
    U Width() const { return Air()?12:15; }
    U Leader() const { return Air()?5:8; }
    float Range() const {
        switch ((n/15+n/360)%5) {
        case 0: return 45.f;
        case 1: return 75.f;
        case 2: return 44.f;
        case 3: return 74.f;
        default:return 95.f;
        }
    }
    reconTarget::Scene Scene() const { return {(n/12)*4+(n/144%2)}; }
    U Mode() const { return n/Width()%24; }
    U Type() const { return Air()?22+n/12%2:(Naval()?24:21); }
    bool Announce() const { return n%7==0; }
    bool Random() const { return Mode()==4 || Mode()==8 || Mode()==16; }
    bool Training() const { return Mode()==5 || Mode()==11 || Mode()==18; }
    bool Commander() const { return Mode()==4 || Mode()==11; }
    float Cutoff() const { return Mode()==9 || Mode()==18?.95f:.5f; }
    const char* Victory() const { return Mode()%3==0?"demoralization":"eradication"; }
    const char* Option() const { return Training()?"/NeuralNetTraining":"/local"; }
    U Seed() const { return n*1213+123; }
    std::vector<float> Scores() const {
        std::vector<float> values(Width(),.125f);
        for (unsigned i=0;i<Width();++i) values[i]=.125f*float((n+13*i)%5);
        if (Mode()==1) std::fill(values.begin(),values.end(),-100.f);
        else if (Mode()==7) std::fill(values.begin(),values.end(),.5f);
        else if (Mode()==9) std::fill(values.begin(),values.end(),.875f);
        else if (Mode()==13) std::fill(values.begin(),values.end(),.375f);
        else if (Mode()==14) values[Leader()]=.875f;
        else if (Mode()==19) values.clear();
        else if (Mode()==23) values.push_back(3.f);
        else {
            values[n%Width()]=1.f;
            if (Mode()==3 || Mode()==6) values[Leader()]=.625f;
        }
        return values;
    }
    U Mask(const char* text) const {
        if (Mode()==2 || Mode()==22) return 0;
        if (Mode()==10 || Mode()==18) return airOrder::TrialData{n}.OrdinalMask(text,4);
        if (!std::strcmp(text,"DEFENSE")) return 0;
        return 15;
    }
};
template<class Driver> int Cases(int count) {
    for (int i=0;i<count;++i) {
        using Role=Data::Role;
        for (auto role:{Role::Air,Role::Land,Role::Naval}) {
            Data d{U(i),role};
            Driver test(d);
            std::printf("case %d %d\n",i,int(role));
            test.Choose();
            test.Close();
            test.Report();
            std::puts("");
        }
    }
    return 0;
}
} // namespace decision
