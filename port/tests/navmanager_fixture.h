#pragma once
#include "path_search.h"

namespace navmanager {
using namespace pathsearch;
constexpr U count=16,groups=5;
inline void Out(U x) { std::printf("%x,",x); }
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Step {
    U unit,group,op,amount;
    float x,z,dir[2];
    B cost[256];
    explicit Step(U i) {
        U seed=0xb41770+i*7919;
        auto next=[&]{ seed=seed*1664525+1013904223;return seed>>8; };
        unit=i<count?i:next()%count;
        group=next()%groups;
        op=next()%12;
        amount=next()%256;
        x=(int(next()%68)-5)*.25f;
        z=(int(next()%68)-5)*.25f;
        for (auto& f:dir) f=i%9?(int(next()%97)-48)*.125f:0;
        if (i%4==0) x=z=5.f;
        for (auto& v:cost) v=B(next());
    }
};
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):4096;
    Driver d;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        Step q(i);
        if (i%251==250) d.Clear();
        if (!d.Exists(q.unit)) d.Create(q);
        else if (q.op==0 || q.op==1) d.Remove(q.unit);
        else if (q.op==2) d.Leave(q.unit);
        else if (q.op==3) d.Drop(q.group);
        else if (q.op==4) d.Layer(q.unit,q.group);
        else {
            d.Join(q.unit,q.group);
            if (q.op==8) d.Handoff(q.unit,q.group);
        }
        d.Show(q);
        for (U j=0;j<64;++j) { U v;std::memcpy(&v,q.cost+4*j,4);Out(v); }
        std::putchar('\n');
    }
    return 0;
}
} // namespace navmanager
