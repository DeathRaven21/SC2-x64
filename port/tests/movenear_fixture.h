#pragma once
#include "platoon_order_fixture.h"

namespace porder {
struct NearCase {
    int i;
    Trial Scene() const { return {i/8}; }
    U Squad() const { return i/3%7; }
    float Radius() const { return i%8==5?-5.f:i%8==6?0.f:5.f; }
    Point Goal() const { return {float(i%9)+2.f,39.5f,float(i%13)+1.75f}; }
    Point Position(int j) const {
        auto p=Goal();
        p.y-=100.f;
        if (i%8==0) return p;
        p.x+=3.f;
        p.z+=i%8==1?4.f:i%8==2?3.99f:i%8==3?4.01f:float(j+3);
        return p;
    }
};
template<class Driver> int NearCases(int n) {
    for (int i=0;i<n;++i) {
        Value(i);
        Driver d(NearCase{i});
        d.Step(1);
        d.Step(0);
        d.Report();
        d.Step(1);
        d.Step(2);
        d.Step(-1);
        std::puts("");
    }
    return 0;
}
} // namespace porder
