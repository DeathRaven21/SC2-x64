#pragma once
#include "platoon_order_fixture.h"

namespace ore {
using namespace porder;
constexpr int K=64;
struct Box { Point low,high; };
struct Scenario {
    int i;
    bool Patrol() const { return (i&1)==0; }
    int Kind() const { return i/2%24; }
    bool Empty() const { return Kind()==0; }
    bool Extra() const { return Kind()==2 || Kind()==17 || Kind()==21; }
    bool Dead(int j) const { return j==0 && (Kind()==1 || Kind()==2); }
    bool Connected() const { return Kind()!=7 && Kind()!=11 && Kind()!=12; }
    bool Capable() const { return Kind()!=14; }
    bool Owner() const { return Kind()!=3; }
    bool Rally() const { return (i/48)%2!=0; }
    bool Air() const { return Kind()!=12; }
    U SortCount() const { return U(33+i%32); }
    U Budget() const { return (i/4)%4==0?0:((i/4)%4==1?1:SortCount()); }
    Point Origin() const { return {120,5,120}; }
    Point Base() const { return {121,6,119}; }
    Point Marker() const { return {12,3,8}; }
    Point Spot(int j) const {
        if (Kind()==8 || Kind()==9) return {170.f+j,0,123.f};
        if (Kind()==10) return {230.f+j%12,0,130.f};
        if (Kind()==16) return {120.f+(j%2?3.f:-3.f),float(j),120.f};
        return {120.f+float((i+37*j)%21-10),float(3*j-68),120.f+float((i*7+j*17)%19-9)};
    }
    Box Bounds(int j) const {
        auto p=Spot(j);
        return {{p.x-.125f,p.y-.125f,p.z-.125f},{p.x+.125f,p.y+.125f,p.z+.125f}};
    }
    U Mask(int j) const {
        if (Kind()==4 || (Kind()==5 && j!=1) || (Kind()==18 && j>0)) return 0x20;
        return (j+1)%5?0x200:0x400;
    }
    float Mass(int j) const {
        if (Kind()==6) return j%2?-1.f:0.f;
        if (Kind()==16 || !j) return 1.f;
        return float(((i+17*j)%7)-2);
    }
    bool State(int step) const { return Kind()==15 && step==3; }
    bool Killed(int step) const { return Kind()==17 && step==2; }
    bool Moves(int step) const { return (i/48)%3!=0 && (step%3)==2; }
    bool Expire() const { return Kind()%2==0; }
};
template<class Pair> int Cases(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):384;
    for (int i=0;i<count;++i) {
        Scenario t{i};
        Pair p(t);
        p.Sort();
        p.Begin();
        int result=p.Step(0);
        if (result!=-1) {
            if (p.Phase()==2) p.Step(1);
            else if (t.Patrol()) {
                for (int j=1;j<20;++j) if (p.Step(j)==-1) break;
            } else if (p.Step(1)!=-1) {
                p.LoseTarget();
                p.Step(2);
            }
        }
        p.Report();
        p.Close();
        std::puts("");
    }
    return 0;
}
} // namespace ore
