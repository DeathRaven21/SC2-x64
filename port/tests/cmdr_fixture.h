#pragma once
#include "platoon_order_fixture.h"

namespace cmdr {
using namespace porder;
struct Scenario {
    int i;
    int Kind() const { return i%24; }
    bool Empty() const { return Kind()==0; }
    bool Dead() const { return Kind()==1; }
    bool Busy() const { return Kind()==3 || Kind()==6; }
    bool HasBase() const { return Kind()!=2; }
    bool Killed() const { return Kind()==12; }
    bool Expired() const { return Kind()==13; }
    bool LoseBase() const { return Kind()==14; }
    bool Eligible() const { return Kind()!=15; }
    bool HasJob() const { return Kind()!=16; }
    bool Allow() const { return Kind()!=18; }
    bool Announce() const { return i%5==2; }
    bool Startup() const { return i%3==0; }
    const char* JobName() const { return i%4?"Solar":"Commander Energy Generator"; }
    const char* Name() const { return "uum0001"; }
    U Behavior() const { return Kind()==20 ? 32:7; }
    U Storage() const { return U(i/24)%8; }
    U Limit() const { return Kind()==17?1:5; }
    U Seed() const { return 0x5c1da571u+U(i)*0x19c2au; }
    float Cost(int k) const { return float(31+(i+5*k)%17)*.375f; }
    float Scale(int k) const { return .5f+.25f*((i+k*5)%8); }
    Point Base() const { return {8,4,8}; }
    Point Spot(int step) const {
        float dx=0;
        switch (Kind()) {
        case 3: case 5: case 18: case 20: dx=step<2?51.f:step==2?50.f:step==3?20.5f:20.f;break;
        case 6: dx=step<2?50.5f:19.f;break;
        case 7: dx=50.f;break;
        case 8: dx=21.f;break;
        case 9: dx=20.f;break;
        case 10: dx=-50.5f;break;
        case 11: dx=step?40.f:60.f;break;
        case 22: dx=step?0.f:51.f;break;
        }
        return {8.f+dx,float(i*2-80),8.f};
    }
};
template<class F> int Cases(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):384;
    for (int i=0;i<n;++i) {
        Scenario q{i};
        F test(q);
        test.Begin();
        for (int step=0;step<7;++step) if (!test.Step(step)) break;
        test.Report();
        test.Close();
        std::puts("");
    }
    return 0;
}
} // namespace cmdr
