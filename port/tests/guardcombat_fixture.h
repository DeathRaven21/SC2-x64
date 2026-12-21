#pragma once
#include "attackorder_fixture.h"

namespace orders {
struct GuardOrder : Order {
    explicit GuardOrder(U n) : Order(n) {}
    // Lead prediction uses the change in position scaled by Entity +0xd0.
    float VelocityScale(bool escort) const { return escort ? float((i/12)%3)*.5f:1.f; }
    bool Visible(U tick) const {
        if (i%17==0) return false;
        if (i%5==0 && tick<11) return false;
        if (i%7==0 && tick>=18 && tick<28) return false;
        return true;
    }
    Point Enemy(U tick) const {
        auto p=Position(tick);
        if (tick>=13 && tick<22 && i%4==2) p.z=14;
        return p;
    }
    bool Dead(U tick) const { return i%3!=0 && tick>=24; }
    bool Enabled(U tick) const { return i%8!=4 || tick<16 || tick>=23; }
    float Radius() const { return float(4+i%6); }
    float Interval() const { return .1f*float(1+i%4); }
};
template<class T> int GuardCases(int argc,char** argv) {
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):1024;
    {
        T test;
        for (U i=0;i<n;++i) {
            std::printf("%u",i);
            GuardOrder order(i);
            test.Begin(order);
            for (U tick=0;tick<40;++tick) {
                std::printf(" |");
                test.Advance(order,tick);
            }
            test.End();
            std::puts("");
        }
        test.Digest();
    }
    T::Finish();
    return 0;
}
} // namespace orders
