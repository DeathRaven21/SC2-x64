#pragma once
#include "platoon_order_fixture.h"

namespace support {
using namespace porder;
struct Box { Point low,high; };
struct Scenario {
    int i;
    int Kind() const { return (i/2)%24; }
    bool Assist() const { return i%2==0; }
    bool Empty() const { return Kind()==0; }
    bool OnlyDead() const { return Kind()==1; }
    bool Extra() const { return Kind()==2 || Kind()==3 || Kind()==18 || Kind()==21; }
    bool HasOwner() const { return Kind()!=4; }
    bool HasSpec() const { return Kind()!=5; }
    const char* Selection() const { return (i/48)%2?"STRUCTURE -MASSEXTRACTION":"FACTORY"; }
    bool Candidate(int j) const {
        if (Kind()==6) return false;
        if (!j) return Kind()==7;
        if (Kind()==9 || Kind()==10 || Kind()==11) return j==1;
        return (j+i/48)%7!=0;
    }
    bool Dead(int j) const { return (!j && (OnlyDead() || Kind()==2)) || (j && (Kind()==8 || ((i+j)%29==0))); }
    bool Unfinished(int j) const { return Kind()!=12 && (Kind()==9 || (i+3*j)%5!=1); }
    bool State54(int j) const { return Kind()==13 || (j==1 && Kind()==14); }
    bool Removed(int j) const { return Kind()==15 || (Kind()==16 && j==1); }
    bool Allowed() const { return Kind()!=17; }
    bool Repairable(int j) const { return Kind()!=18 && (i+j)%17!=2; }
    bool Engineer(int j) const { return Kind()!=10 || j!=4; }
    bool Guard(int j,int k) const {
        if (Kind()==9 || Kind()==10) return k!=j;
        if (Kind()==11) return k==0 || k>=3;
        return j!=k && ((i+j*7)>>(k%4)&1)!=0;
    }
    bool Foreign(int j) const { return j && !(j==1 && Extra()) && (Kind()==19 || ((i/48+j)%8==6)); }
    bool Kill() const { return Kind()==20; }
    bool Expire() const { return Kind()==21; }
    float Radius() const { return Kind()==22?1.25f:Kind()==23?2.f:float(i/48%4+4); }
    Point Base() const { return {3,2,4}; }
    Point Location(int j) const {
        if (j==0) return {10,2,8};
        if (Kind()==22) return Base();
        if (Kind()==23) return {10,2,8};
        if (Kind()==9 || Kind()==10 || Kind()==11) return {6,2,6};
        return {float((i/48+4*j)%13+1),2,float((i/48+3*j+1)%10+1)};
    }
    Box Bounds(int j) const {
        Point p=Location(j);
        return {{p.x-.5f,1.5f,p.z-.5f},{p.x+.5f,2.5f,p.z+.5f}};
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):384;
    for (int i=0;i<n;++i) {
        Scenario q{i};
        Driver d(q);
        d.Begin();
        if (d.Step(false)!=-1) d.Step(true);
        d.Report();
        d.Close();
        std::puts("");
    }
    return 0;
}
} // namespace support
