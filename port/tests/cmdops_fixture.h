#pragma once
#include "cmdlist_fixture.h"

namespace cmdops {
using cmdlist::Check;
using cmdlist::Show;
using cmdlist::U;
constexpr unsigned size=12;
inline U Type(U round,U index) {
    if (!index) return round%46;
    if (index==1 || index==4) return 18;
    if (index==3) return 20;
    if (index==6) return 40;
    if (index==8) return 9;
    return (round+index*7)%46;
}
inline U Sequence(U round,U index) {
    return round%4 ? (17-index*3+round)%9 : ~0u;
}
inline void State(U queue,U event,U count,U first,bool dirty,bool marked) {
    std::printf("(%u:%u,%u,%u,%d%d)",queue,event,count,first,dirty,marked);
}
inline void Command(bool attached,bool dirty,bool paid,float mass,float energy) {
    std::printf("%d%d%d:%g:%g ",attached,dirty,paid,double(mass),double(energy));
}
inline const char* Category(U i) {
    switch ((i/2)%3) {
    case 0: return "UPGRADEMODULE";
    case 1: return "upgrademodule";
    default: return "UPGRADEMODULE_";
    }
}

template<class Driver> int Cases(U n,const char* path) {
    Driver::Init();
    for (U i=0;i<n;++i) {
        FILE* log=std::fopen(path,"w+b");
        Check(log);
        {
            Driver d(i,i%3?log:nullptr);
            d.GuardOrders(i);
            d.Reset();
            d.Pop();
            Show(d.RemoveAt(0));
            Show(d.RotateAt(0));
            d.Append(0);d.Append(1);d.Append(2);d.Append(3);
            d.Insert(4,1);
            d.Insert(5,-1);
            d.Append(6);
            d.Insert(1,0); // duplicate participant
            d.Trace();
            d.Reset();
            d.RotateFront();
            d.Trace();
            Show(d.RotateAt(i%9));
            Show(d.Rotate(5)); Show(d.Rotate(9));
            Show(d.Remove(6));
            Show(d.Remove(11));
            d.Trace();
            d.Select(1);
            for (U j=7;j<size;++j) d.Append(j);
            d.Append(1); // membership can suppress insertion in another queue
            d.Trace();
            d.Reset();
            d.SetRemaining(0,0);
            d.SetRemaining(2,0); // non-front removal addresses the primary queue
            d.SetRemaining(4,-2);
            d.SetRemaining(99,0);
            d.Trace();
            d.Pop();
            d.RotateFront();
            Show(d.RemoveAt(1));
            Show(d.RemoveAt(12));
            d.Trace();
            d.Select(0);
            d.Reset();
            d.SetRemaining(0,0);
            d.Clear();
            d.Trace();
            d.Insert(7,-1);
            d.Select(1);
            d.Trace();
            d.Close();
        }
        std::rewind(log);
        for (int c;(c=std::fgetc(log))!=EOF;) std::putchar(c);
        std::fclose(log);
        std::puts("");
    }
    std::remove(path);
    return 0;
}
} // namespace cmdops