#pragma once
#include "platoon_order_fixture.h"

namespace ptarget {
using namespace porder;
struct Scenario {
    int n;
    int Priorities() const { return n%11==0?0:n%5==0?1:3; }
    bool InTier(int k,int i) const {
        if (n%5==0) return true;
        return (n+3*i+5*k)%7<3;
    }
    bool All(int i) const { return (n+5*i)%13!=8; }
    bool Own(int i) const { return (n+3*i)%5==3; }
    bool Visible(int i) const { return (n+3*i)%9!=8; }
    bool Dead(int i) const { return (n+4*i)%19==3; }
    bool Attached(int i) const { return (n+7*i)%13==4; }
    bool Flag(int i) const { return (n*7+i)%17==3; }
    U Layer(int i) const { return (n+3*i)%2?16:1; }
    U Mask(int i) const { return n%7==5?0:i==0?1:16; }
    bool Attacker(int i) const { return (n+i)%7!=4; }
    bool Building(int i) const { return (n+i*5)%9==3; }
    Point Position(int i) const {
        if (n%5==0) return {i==4?4.f:12.f,i==3?0.f:3.f,8.f};
        return {float((i*11+n)%13+2),float((n+i*3)%9),float((n*3+i*7)%13+2)};
    }
    float Radius() const { return n%4==2?4.f:16.f; }
};
template<class Driver> int Cases(int count) {
    for (int t=0;t<count;++t) {
        Scenario s{t};
        Driver d(s);
        Value(t);
        for (int i=2;i<N;++i) d.CanAttack(i);
        Point p{8,0,8};
        for (U side:{1u,2u,3u}) for (bool gated:{false,true})
            d.Find(1,side,gated,p,s.Radius());
        d.Find(3,2,true,p,16);
        std::puts("");
    }
    return 0;
}
} // namespace ptarget
