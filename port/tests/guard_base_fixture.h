#pragma once
#include "recon_target_fixture.h"

namespace guardBase {
using namespace porder;
struct Plan {
    U i;
    bool expansion=false;
    U Type() const { return expansion?3:26+i%3; }
    bool Initial() const { return i%3; }
    bool Graph() const { return i%4<2; }
    bool Airlift() const { return i%8==3; }
    bool Site() const { return i%14!=0; }
    float Gun() const { return i%5==0?5.f:i%5==1?18.f:65.f; }
    int Arrival() const { return i%4==1?2:1; }
    int Air() const { return i%6==2?-8:3; }
    int Surface() const { return i%4==0?0:2; }
    Point Start() const { return i%5==0 || Airlift()?Point{81,5,68}:Point{6,2,7}; }
    Point Home() const { return {55,0,49}; }
    Point Bend() const { return {31,1,39}; }
    U Sample() const { return i/3; }
    reconTarget::Scene Scene() const { return {4*Sample()}; }
    bool Active() const { return Sample()%17!=2; }
    bool Bound() const { return Sample()%19!=4; }
    bool Pool() const { return Sample()%3!=1; }
    bool Phase() const { return Sample()%13==6; }
    bool Marker() const { return Sample()%4!=2; }
    bool Hit(const char* s,U j) const {
        if (Sample()%13==5) return false;
        if (std::strstr(s,"EXPERIMENTAL")) return !((j+Sample())%6);
        return (j+Sample())%7 && (!std::strstr(s,"-AIR") || j!=1);
    }
    float Radius() const { return Sample()%4==0?113.f:17.f; }
    Point Center() const { return Sample()%7==1?Point{102,2,5}:Sample()%11==3?Point{}:Point{8,2,8}; }
    Point Rally() const {
        return {Sample()%3?36.f:0.f,0,Sample()%5?54.f:0.f};
    }
    int Threat() const { return Sample()%9<2?0:Sample()%9==6?-2:32; }
    U Change() const { return Sample()%5; }
};
template<class Driver> int Cases(int n) {
    for (bool expansion:{false,true}) for (int i=0;i<n;++i) {
        Plan t{U(i),expansion};
        Value(i);
        Driver d(t);
        for (int j=0;j<(expansion?11:8);++j) {
            int result=d.Step(j);
            if (result!=10 && !(expansion && result==1)) break;
        }
        d.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace guardBase
