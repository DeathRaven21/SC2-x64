#pragma once
#include "cmdr_fixture.h"

namespace reconTarget {
using namespace porder;
struct Scene {
    U n;
    bool Mixed() const { return n%4!=0; }
    bool Own(U i) const { return Mixed() && (i+n)%8==0; }
    bool Dead(U i) const { return Mixed() && (i+n)%15==0; }
    bool Attached(U i) const { return Mixed() && (i+n)%11==0; }
    bool Visible(U i) const { return !Mixed() || (i+n)%7; }
    bool Remember(U i) const { return !Mixed() || (i+n)%6; }
    bool Included(U i) const { return !Mixed() || (i+n)%5; }
    bool Armed(U i) const { return (n+3*i)%3!=i%2; }
    bool Vehicle() const { return n%13!=3; }
    bool Alternate(U i) const { return (i+n)%2; }
    U Layer(U i) const { return 1u<<((i+n)%3); }
    U FireMask() const { return Mixed()?1:7; }
    U Footprint(U i) const { return (i+n)%4==0?0x201:0x101; }
    U First(U i) const { return 1+((i+n/3)%(N-1)); }
    float Health(U i) const { return float((n/4+i*37)%10); }
    float Energy(U i) const { return n%19?float((i+n)%7):1; }
    float Mass(U i) const { return n%19?float((i*7+n)%4):1; }
    Point Position(U i) const {
        if (n%23==2) return {8,2,8};
        if (n%17==0) return {i%2?8.f:11.f,2.f+5.f*i,12};
        return {1.f+float((n+3*i)%14),2.f+float((n/5+i*i)%5),1.f+float((n/7+7*i)%14)};
    }
    U Side() const { return n%9==1?1:2; }
};
template<class Driver> int Cases(int count) {
    for (int i=0;i<count;++i) {
        Scene s{U(i)};
        Driver d(s);
        for (U metric=0;metric<=6;++metric) {
            for (float range:{-1.f,0.f,5.f,20.f}) {
                d.Select(1,metric,s.Side(),false,{8,2,8},range);
                d.Select(1,metric,s.Side(),true,{8,2,8},range);
            }
            d.Select(2,metric,2,false,{8,2,8},5.f);
            d.FromSquad(1,metric,s.Side(),false,{});
            d.FromSquad(1,metric,s.Side(),false,{8,2,8});
            d.FromSquad(1,metric,s.Side(),true,s.Position(0));
            d.FromSquad(2,metric,s.Side(),false,{8,2,8});
        }
        d.Close();
        std::puts("");
    }
    return 0;
}
} // namespace reconTarget
