#pragma once
#include "platoon_order_fixture.h"
#include "aiorders_fixture.h"

namespace engtest {
using namespace porder;
struct Case {
    int t;
    int Kind() const { return t%23; }
    int Variant() const { return t/23; }
    int Location() const { return Kind()==6?0:Kind()==7?2:3; }
    bool Direct() const { return Kind()==10 || Kind()==11 || Kind()==16 || Kind()==17; }
    bool Alive() const { return Kind()!=14; }
    bool Order() const { return Kind()!=13; }
    bool Reachable() const { return Kind()!=8 && !Carry(); }
    bool Assigned() const { return Kind()!=9; }
    bool HasPoint() const { return Kind()!=5; }
    bool Scheduled() const { return Kind()==15; }
    bool HasSpec() const { return Kind()!=18; }
    bool Blocked() const { return Kind()==17; }
    bool Missing() const { return Kind()==19; }
    bool Path() const { return Variant()%3!=0 || Gate(); }
    bool Amphibious() const { return Variant()&1; }
    const char* GraphName() const { return Amphibious()?"AmphibiousGraph":"LandGraph"; }
    bool Transit() const { return Gate() || Carry(); }
    Point Middle() const { return {5,18,5}; }
    float Penalty() const { return Gate()?1200.f:0.f; }
    bool Gate() const { return Kind()==21; }
    bool Carry() const { return Kind()==22; }
    bool UseBase() const { return Kind()==20; }
    const char* Building() const {
        const char* names[]{"Plant","LandFactory","SeaFactory","AirFactory","LandGantry","AirGantry",
                            "AssaultGantry","UtilityGantry","Plant","ExperimentalGantry"};
        return names[Variant()%10];
    }
    const char* Faction() const {
        const char* ids[]{"uul0001","ucl0001","uil0001"};
        return ids[Variant()%3];
    }
    float Energy() const { return 3.f+Variant()%5; }
    float Mass() const { return 5.f+Variant()%4; }
    float Scale(int r) const { return (t+r)%3==0?1.25f:1.f; }
    float Held(int r) const { return Kind()==r+1 ? .125f:100.f; }
    float Reserved(int r) const {
        float cost=(r==0?Energy():Mass())*Scale(r);
        if (Kind()==3+r) return cost-.25f;
        if (Kind()==20) return cost+.09375f;
        return cost;
    }
    Point Goal() const { return {8,2,8}; }
    Point Builder() const { return {3,1,4}; }
    void Terrain(aiorders::Data& b) const {
        b.primary={2,2,15,0,0,-50,50};b.layers=15;
        b.variation=5;b.mobile=0;b.active=false;b.restriction=1;
        b.mask=0;b.fill=false;b.area={6,6,10,10};
        std::fill_n(b.heights,17*17,std::uint16_t(256+t%100));
        if (Blocked()) b.layers=0;
    }
};

template<class Driver> int Cases(int n) {
    for (int i=0;i<n;++i) {
        Case c{i};
        Value(i);
        Driver d(c);
        d.Begin();
        if (c.Scheduled()) d.Tick();
        else {
            d.Step();
            if (d.Phase()==1 || d.Phase()==2) d.Step();
            if (d.Phase()==2) {
                d.Shift();
                for (int j=0;j<11 && d.Phase()==2;++j) d.Step();
            }
            if (d.Phase()==3 && c.Alive()) d.Step();
        }
        d.Report();
        d.Close();
        std::puts("");
    }
    return 0;
}
} // namespace engtest
