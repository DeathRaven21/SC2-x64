#pragma once
#include "path_search.h"

namespace navformation {
using namespace pathsearch;
constexpr U maxMembers=10;
inline void Out(U n) { std::printf("%x,",n); }
struct Member {
    Cell goal,cell;
    float x,z,gx,gz,speed,radius,heading,offset;
    U flags,mode;
};
struct Case {
    U count,leader,flags,placement,delay,seed,op;
    float heading,reach;
    Cell goal;
    Member agents[maxMembers];
    bool choose=false;
    U center=0,routeFlags=0,skip=0;
    B cells[width*height]{};
    explicit Case(U i):seed(0xb3dae0+i*7919) {
        auto next=[&]{seed=seed*1664525+1013904223; return seed>>8;};
        auto number=[&]{return (int(next()%81)-40)*.125f;};
        count=2+next()%(maxMembers-1);
        leader=next()%(count+1);
        flags=next()&23;placement=(i%5?1:3);
        delay=i%4?next()%16:1;
        heading=number();reach=float(next()%20)*.25f;
        goal=i%2?Point(11,17):Point(-1,-1);
        op=i%9;
        for (auto& a:agents) {
            a.goal=next()%3?Point(11,17):Point(int(next()%20),9);
            a.x=number()+12;a.z=number()+14;
            if (i%19==7) a.x+=100;
            a.cell=Point(int(a.x),int(a.z));
            a.gx=a.x+number();a.gz=a.z+number();
            a.speed=float(next()%6)*.75f;
            a.radius=float(next()%18)*.25f;
            a.heading=number();a.offset=number();
            a.flags=next();
            a.mode=i%5==1?2+next()%2:next()%8;
        }
        if (i>=8192) {
            choose=true;
            flags|=(next()&8)|1;
            placement=i%11==2;
            if (i%3) leader=0;
            center=next()&1;
            routeFlags=next()%5?0:(next()&65);
            skip=next()%9==3;
            for (auto& x:cells) x=B(next()|16);
        }
    }
};
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):16384;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        Case d(i);
        Driver driver(d);
        driver.Probe(d);
        driver.Report(d);
        std::putchar('\n');
    }
    return 0;
}
} // namespace navformation
