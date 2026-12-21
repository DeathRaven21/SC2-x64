#pragma once
#include "platoon_order_fixture.h"
#include <memory>

namespace pcarr {
using porder::Point;
using porder::U;
using porder::Value;
constexpr int actors=70;
struct Case {
    int t;
    int Count() const { return t%9==0?actors:t%8==1?42:5+t%26; }
    int Pool() const { return t%9==0?actors-2:Count()-t%5; }
    int SortCount() const { return t%4?Count():actors; }
    int Budget() const { return t%4?SortCount():0; }
    bool HasPool() const { return t%23!=0; }
    bool Available(int i) const { return i<Pool() && (t*7+i*3)%13!=4; }
    bool Heavy(int i) const { return (t*11+i*3)%7<2; }
    bool Carrier(int i) const { return (i<Pool() || t%3==0) && (t*3+i*7)%11!=8; }
    int Slots(int i) const { return (t*5+i*3)%13-1; }
    int Required(int i) const { return (i<Pool() && t%4)?0:(i*7+t)%10; }
    int Move(int i) const { return (i*3+t)%7; }
    bool Dead(int i) const { return (t+i*7)%31==1; }
    Point Position(int i) const {
        int j=(i*17+t*7)%((t%6)*11+1);
        return {float(j%9),float(i*3),float((j*7)%23)};
    }
    Point Goal() const { return {float(t%14),-100.f,float((t*13)%18)}; }
};
template<class Driver> int Run(int n) {
    for (int t=0;t<n;++t) {
        auto d=std::make_unique<Driver>(Case{t});
        Value(t);
        d->Sorted();
        d->Select(0,-1);
        d->Select((t*13)%109,t%6);
        d->Select(t%9==0?2048:30,1+t%3);
        d->Team();
        std::puts("");
    }
    return 0;
}
} // namespace pcarr
