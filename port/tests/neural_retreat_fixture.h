#pragma once
#include "neural_air_fixture.h"

namespace retreat {
using namespace porder;
struct TrialData {
    U n;
    reconTarget::Scene Scene() const { return {4*(1+n/4)}; }
    U Kind() const { return n%16; }
    bool Strategic() const { return Kind()<12; }
    bool Targets() const { return n%23!=13; }
    bool Defenses() const { return Kind()!=12; }
    bool Threat() const { return n/16%2; }
    enum class Role { Air,Land,Naval };
    void WaterGrid(std::uint8_t* regions,std::uint8_t* costs,std::uint16_t* heights) const {
        for (int z=0;z<256;++z) for (int x=0;x<256;++x) {
            auto i=z*256+x;
            auto mode=n/16%4;
            regions[i]=mode==1 && x>110?255:1;
            costs[i]=mode==2 || (mode==3 && x%4!=2)?255:1;
            heights[z*257+x]=std::uint16_t((3*x+z)%4096);
        }
    }
    Point Origin() const { return {64,12,64}; }
    const char* Name(U i) const { return i==0?"INITIAL":i==1?"near":"west"; }
    bool Active(U i) const { return i==0 || Kind()>=8; }
    Point Base(U i) const {
        if (i==1) return {170,4,64};
        if (i==2) return {64,8,170};
        switch (Kind()) {
        case 0: return {145,7,64};
        case 1: return {144,6,64};
        case 2: return {139,13,64};
        case 3: return {104,14,64};
        case 4: return {105,15,64};
        default: return {215,9,64};
        }
    }
    Point Defense() const {
        constexpr float d[]={170,160,159,40,41,40,41,124,232,51,38,145};
        return {64,2,64+d[n%12]};
    }
    bool Occupied() const { return Kind()!=7; }
    Point Sentinel() const { return {91,3,17}; }
    Point DefenseUnit(U i) const { return {i==3?5.f:8.f,1.f+float(i),i==4?4.f:7.f}; }
};
inline void Show(Point p) { Value(Bits(p.x));Value(Bits(p.y));Value(Bits(p.z)); }
template<class Driver> int Cases(int count) {
    for (int i=0;i<count;++i) {
        using Role=TrialData::Role;
        for (auto role:{Role::Air,Role::Land,Role::Naval}) {
            TrialData t{U(i)};
            Driver d(t);
            std::printf("case %d\n",i);
            d.RunRetreat(role);
            d.Close();
            d.Report();
            std::puts("");
        }
    }
    return 0;
}
} // namespace retreat
