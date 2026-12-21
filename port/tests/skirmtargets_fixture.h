#pragma once
#include "platoon_order_fixture.h"
#include <vector>

namespace attack {
using namespace porder;
struct TrialData {
    int i;
    int Count() const { return (i*19)%113; }
    int Budget() const { return i%4==0?0:i%4==1?1:Count(); }
    int Alerts() const { return (i*17)%23; }
    unsigned Tick() const { return 70+i*17; }
    unsigned Expiry(int j) const { return Tick()+((i+j*3)%7)-3; }
    Point Spot(int j) const { return {float(j*7),float(i%5),float((13*j+37*i)%211)}; }
    float Priority(int j) const { return i%3 ? float((j*37+11*i)%13-3)*.1f:0.f; }
    float Distance(int j) const { return i%7?float((j*7+i*19)%23):1.f; }
    float Threat(int j) const { return i%5?float((j*3+i*2)%7-4):0.f; }
};
template<class Test> int Cases(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):512;
    Test test;
    for (int i=0;i<n;++i) {
        TrialData q{i};
        Value(i);
        test.AlertSnapshot(q);
        test.Sort(q);
        std::puts("");
    }
    return 0;
}
} // namespace attack
