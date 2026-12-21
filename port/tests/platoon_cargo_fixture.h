#pragma once
#include "platoon_order_fixture.h"

namespace pcargo {
using namespace porder;

struct Case {
    int t;
    bool flight=false;
    int Variant() const { return t/19; }
    int Kind() const { return t%19; }
    bool Carrier(int i) const { return i>=3 && (flight || Kind()!=1); }
    bool Eligible(int i) const { return flight || (Kind()!=2 && (t+i)%6!=2); }
    bool Dead(int i) const { return !flight && Kind()==3 && i%2; }
    bool Built(int i) const { return flight || Kind()!=4 || i%2; }
    bool Has(int i) const { return Carrier(i) && (flight || Kind()!=5 || i==4); }
    bool Allowed(int i) const { return flight || (Kind()!=6 && (t*7+i)%13!=3); }
    bool Loadable(int i,int j) const { return flight || (Kind()!=7 && (t*11+i+j)%4); }
    int Slots(int i) const {
        if (flight) return 14;
        if (Kind()==8) return 0;
        if (Kind()==9) return 4;
        return (t*5+i*7)%17-2;
    }
    int Used(int i) const { return flight||Kind()==8||Kind()==9?0:(i+t)%4; }
    int Reserved(int i) const { return flight||Kind()==8||Kind()==9?0:(i*3+t)%3; }
    int Required(int i) const {
        if (Carrier(i)) return 0;
        if (flight) return 4;
        return Kind()==9?4:(t*3+i)%9;
    }
    int Squad(int i) const {
        if (Carrier(i)) return flight?0:Kind()==10?3:5;
        return flight?4:Kind()==11?0:1+(i+Variant())%4;
    }
    Point Position(int i) const { return {float(4+i),float(i*7),float(3+i)}; }
    Point Goal() const { return {float(6+Variant()%9),12.5f,float(6+t%6)}; }
    Point Base() const { return {3.5f,7,4.25f}; }
};
template<class Driver> int Cases(int n) {
    for (int t=0;t<n;++t) {
        Case q{t};
        Value(t);
        Driver d(q);
        d.Load();
        d.Unload(q.Goal());
        d.Return(q.Base());
        d.Describe();
        d.Report();
        std::puts("");
    }
    return 0;
}
} // namespace pcargo
