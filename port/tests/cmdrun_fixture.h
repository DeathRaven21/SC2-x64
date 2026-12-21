#pragma once
#include "cmddb_fixture.h"

namespace cmdrun {
using commanddb::Show;
using commanddb::Check;
using commanddb::U;
constexpr U count=11;
inline U Type(U n,U i) {
    constexpr U first[]{2,18,20,12,12,9,10,1,27};
    return i==0 ? first[n%9]:i==1 ? 18:i==3 ? 9:2;
}
inline int Target(U n) { return n%9==3 ? 1:2; }
inline int Duration(U n,U index) { return int(1+((n+index)%3)); }
inline int Result(U n,U index) { return int((n/9+index)%4); }
inline bool Skip(U n,U index) { return index==6 || (index==9 && n%2); }
inline void State(bool issued,bool idle,U result,bool waiting,U ticks,bool child,
                  U type,U entries,bool waitingIL,U ticksIL,U tasks,U pending) {
    std::printf(" %d%d%u%d%u%d.%u.%u.%d%u.%u.%u ",issued,idle,result,waiting,
                ticks,child,type,entries,waitingIL,ticksIL,tasks,pending);
}
inline void Entry(bool attached,bool dirty,int remaining) {
    std::printf("%d%d%d",attached,dirty,remaining);
}
inline int ChildStep(U n,U index,int& runs,int* output) {
    Show(0xb0+index);
    if (++runs<=Duration(n,index)) return 1;
    if (output) *output=Result(n,index);
    return -1;
}

template<class Driver> int Cases(U rounds) {
    Driver::Init();
    for (U n=0;n<rounds;++n) {
        {
            Driver d(n);
            d.Trace();
            d.Tick();                        // empty queues
            d.Block(n%5+1);
            d.Add(0);
            d.Tick();
            d.Block(0);
            d.Tick();
            if (n%3!=0) d.Add(1);
            d.AddImmediate(5);
            d.AddImmediate(6);
            d.AddImmediate(7);
            d.AddImmediate(8);
            d.Wake();
            d.Tick();
            if (n%4==0) d.Detach();
            if (n%4==1) d.Cancel();
            d.Tick();
            d.Wake();
            for (int i=0;i<6;++i) d.Tick();
            d.Clear();
            d.Tick();
            d.Add(2);
            d.Tick();
            d.Clear();                        // delete a pending child
            d.Tick();
            d.Add(3);
            d.Repeat();                       // returning from a completed factory build
            d.Tick();
            d.Clear();
            d.Add(4);
            d.AddImmediate(9);
            d.Wake();
            d.Tick();
            d.AddImmediate(10);
            if (n%2) d.Detach();
            d.Tick();
            d.Trace();
        }
        Driver::CheckClean();
        std::puts("");
    }
    return 0;
}
} // namespace cmdrun
