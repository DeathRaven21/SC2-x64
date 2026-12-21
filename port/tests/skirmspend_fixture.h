#pragma once
#include "skirmres_fixture.h"

namespace skirmspend {
using namespace skirmres;
constexpr const char* Names[]{"alpha","reserve-lane-long"};
struct Data {
    U n;
    float Energy() const { return float(n%11)*19.123f; }
    float Mass() const { return float(n%23)*6.92f; }
    float Weight(U i) const { return float((n+i)%6)*.0925f; }
    float Charge() const { return 3.71f*float(n%42)+1.5f; }
    float Income() const { return .81f*float(n%17)+12.56f; }
    U Count() const { return n%7 ? 2:0; }
    U Type() const { return n%5; }
};

template<class Fixture> int Cases(int argc,char** argv) {
    int count=argc>1 ? std::atoi(argv[1]):128;
    for (int i=0;i<count;++i) {
        Data d{U(i)};
        Fixture f(d);
        f.Initial();
        f.Query();
        f.Weight("alpha",i%2 ? 1.3f:-.125f);
        f.Weight("reserve-lane-long",.3031f);
        f.Weight("unknown",.3f);
        f.Parameters();
        f.Show();
        f.Income(d.Income());
        f.Show();
        for (U j=0;j<3;++j) {
            f.Charge(d.Charge()+4.337f*j,d.Type(),j);
            f.Show();
        }
        f.Beat(d.Income()*1.71f);
        f.Show();
        if (i%53==0) f.Print();
        std::puts("");
    }
    return 0;
}
} // namespace skirmspend
