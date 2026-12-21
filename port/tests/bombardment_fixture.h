#pragma once
#include "recon_target_fixture.h"

namespace bombardment {
using namespace porder;
struct Case {
    U i;
    bool Tactical() const { return i&1; }
    unsigned Type() const { return Tactical()?14:12; }
    unsigned Sample() const { return i/2; }
    reconTarget::Scene Scene() const { return {Sample()}; }
    bool Water() const { return Sample()%3!=1; }
    bool Disabled(unsigned j) const { return (Sample()+j)%6==2; }
    int Economy(unsigned j) const { return int((Sample()+j*(Sample()%4))%8)-2; }
    float Radius() const {
        constexpr float ranges[]={0.f,10.f,32.f,60.f,64.f,96.f,145.f,199.f,200.f,255.f};
        return ranges[Sample()%10];
    }
    Point Origin() const { return {8.f+float(Sample()%3)*40.f,2,8}; }
    Point Position(int j) const {
        if (Sample()%3==2) return Scene().Position(j);
        return {float((13*j+Sample()*17)%120)+.5f,float(j),float((Sample()+j*29)%120)+.25f};
    }
    Point Expansion(unsigned step) const {
        if (step || Sample()%4==0) return {};
        return Position(1+(Sample()/4)%4);
    }
    bool Enemy(unsigned step) const { return step<3 && Sample()%19!=5; }
    int Score(unsigned cell,unsigned step) const {
        if (step>=2 || (!step && Sample()%7==1)) return 0;
        return int((Sample()*29+cell*(5+Sample()%11)+step*4)%23)-9;
    }
    bool Allowed() const { return Sample()%9!=3; }
    bool ArtillerySquad() const { return Sample()%4==0; }
    unsigned Height(int index) const { return ((index*17+Sample())%200)*16; }
};
template<class Driver> int Cases(int count) {
    for (int i=0;i<count;++i) {
        Case q{U(i)};
        Value(i);
        Driver d(q);
        for (int j=0;j<4;++j) d.Step(j);
        d.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace bombardment
