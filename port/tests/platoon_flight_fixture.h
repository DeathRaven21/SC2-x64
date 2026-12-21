#pragma once
#include "platoon_cargo_fixture.h"

namespace flight {
using namespace porder;

struct Scenario {
    int t;
    int Kind() const { return t%24; }
    int Variant() const { return t/24; }
    pcargo::Case Base() const { return {t,true}; }
    bool Initial() const { return Variant()%2; }
    bool Respond() const { return Kind()!=1; }
    bool Many() const { return Kind()==17; }
    int Slots(int i) const { return Many()?(i==3?6:8):Respond()?14:0; }
    bool Eligible(int i) const { return Kind()!=6 && !(Kind()==5 && i>=3); }
    bool Dead(int i) const { return (Kind()==2||Kind()==19) && i<3; }
    bool NoBase() const { return Kind()==7 || Kind()==10; }
    bool Timeout() const { return Kind()>=7 && Kind()<=11; }
    bool Loaded(int i) const { return Kind()==11 || (Kind()>=9 && i==0); }
    bool MissingPool() const { return Kind()==20; }
    bool Disconnected() const { return Kind()==21; }
    bool Graph() const { return Kind()!=13 && (Variant()%4!=0 || Kind()>=14); }
    bool Blocked() const { return Kind()==15; }
    bool NoRegion() const { return Kind()==16; }
    bool HasStored() const { return Kind()==12; }
    bool Invalid() const { return Kind()==22; }
    bool Air() const { return Variant()%5==4; }
    bool Water() const { return Variant()%2!=0; }
    int Move(int i) const { return Invalid()?7:i>=3 || Air()?5:1; }
    float Weight() const { return float(1+Variant()); }
    Point Start() const { return {5,7,4}; }
    Point Waypoint() const { return {9,7,7}; }
    Point Goal() const { return {13.25f,float(Variant()),12.5f}; }
    Point Home() const { return {5,3,6}; }
    Point Origin() const { return {7,0,9}; }
};

struct Grids {
    std::uint8_t region[32*32]{},cost[32*32]{};
    explicit Grids(Scenario q) {
        std::memset(region,q.NoRegion()?255:1,sizeof(region));
        std::memset(cost,q.Blocked()?255:7,sizeof(cost));
        if (q.Kind()==14 || q.Variant()%3==1) cost[12*32+13]=255;
    }
};
template<class Driver> int Cases(int n) {
    for (int t=0;t<n;++t) {
        Value(t);
        Scenario q{t};
        Driver d(q);
        d.Begin();
        for (int i=0;i<6 && d.Phase()==0;++i) {
            auto r=d.Step();
            if (r!=50) break;
        }
        if (q.Kind()==19) d.Step();
        if (d.Phase()==1) {
            if (q.Kind()==3) d.Kill();
            if (d.Step()==30) {
                d.Step();
                d.Resolve();
                if (q.Kind()==4) d.Reduce();
                if (d.Step()==30) d.Step();
            }
        }
        if (d.Phase()==2) {
            d.Step();
            d.Step();
            if (q.Timeout()) {
                d.Payload();
                for (int i=0;i<15 && d.Phase()==2;++i)
                    if (d.Step()!=30) break;
                d.Resolve();
            } else {
                d.Resolve();
                if (d.Step()==30) d.Step();
            }
        }
        if (d.Phase()==3) {
            d.Step();
            d.Step();
            d.Step();
            d.Resolve();
            if (q.HasStored()) d.Hold(true);
            if (d.Step()==20) d.Step();
            if (d.Phase()==3) {
                d.Hold(false);
                d.Step();
                d.Step();
                d.Resolve();
                if (d.Step()==20) d.Step();
            }
        }
        d.Report();d.Describe();d.Close();
        std::puts("");
    }
    return 0;
}
} // namespace flight
