#pragma once
#include "path_search.h"

namespace navindex {
using namespace pathsearch;
constexpr U count=48,planes=5;
inline void Value(U x) { std::printf("%x,",x); }
inline void Pair(U a,U b) { Value(0x10000+a*256+b); }
struct Step {
    U agent,plane,mask,op,skip;
    float radius,padding,x,z,reach;
    bool push;
    Step(U i) {
        U s=i*7919+0x987943;
        auto next=[&] { s=s*1664525u+1013904223u;return s>>8; };
        float sizes[]{0.f,.1f,.499f,.5f,.999f,1.f,2.f,4.f,8.f,16.f,64.f,128.f};
        agent=i<count?i:next()%count;
        plane=i<count ? 0:next()%planes;
        mask=i%7 ? next()&15:~0u;
        op=i<count ? 0:next()%8;
        skip=i%3 ? next()%count:count;
        radius=sizes[next()%12];
        padding=i%6 ? 0.f:.125f;
        x=float(next()%512)*.0625f;
        z=float(next()%512)*.0625f;
        if (i%7==0) x=z=10;
        if (i%17==0) x=-x;
        reach=float(next()%100)*.125f;
        push=next()%3;
    }
};
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):4096;
    Driver d;
    for (U i=0;i<n+count;++i) {
        Step q(i);
        std::printf("%u ",i);
        d.Apply(q);
        if (i>=count) {
            d.Show(q.agent);
            d.Query(q);
            d.Area(q);
            if (!(i%8)) d.Pairs();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace navindex
