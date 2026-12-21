#pragma once
#include "attack_path_fixture.h"

namespace travel {
using namespace porder;
struct Case {
    U n;
    bool Lift() const { return n%2; }
    U Index() const { return n/2; }
    bool Initial() const { return Index()%3==1; }
    bool Gate() const { return Index()%11!=2; }
    bool Block() const { return Index()%6==1; }
    int Threat(int cell,int type) const {
        if (cell!=15) return 0;
        if (type==4) return Index()%5==0?20:19;
        if (type==6) return Index()%7==1?19:20;
        return 0;
    }
    Point Device() const {
        return {12.f+float(122+Index()%5),9,11};
    }
    float Range() const { return Index()%11==5?5.f:200.f; }
    U Size() const { return Lift() && Index()%13==0?0:2+Index()%2; }
    Point Stop(U i) const {
        if (!i) return attackPath::start;
        if (i==1) return {111.f+float(Index()%3),2.25f,11.f};
        return {110.f,11.f+float(Index()%4),102.f};
    }
    float Radius() const { return float(n%130)*.25f; }
    const char* Script() const {
        switch (n%4) {
        case 0: return "result='nil' p={}";
        case 1: return "result='false' p={DrawDebugCircle=false}";
        case 2: return "result='start' p={DrawDebugCircle=function(self,v,r) "
                       "result=tostring(self==p)..'/'..v[1]..'/'..v[2]..'/'..v[3]..'/'..r end}";
        default:return "result='start' p={DrawDebugCircle=function(self,v,r) result=tostring(r) return false end}";
        }
    }
};
template<class Driver> int Cases(int n) {
    for (int i=0;i<n;++i) {
        Value(i);
        Case t{U(i)};
        Driver d(t);
        d.Debug();
        d.Travel();
        d.Close();
        std::puts("");
    }
    return 0;
}
} // namespace travel
