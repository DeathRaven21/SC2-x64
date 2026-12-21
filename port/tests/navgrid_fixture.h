#pragma once
#include "navformation_fixture.h"

namespace navformation {
struct GridCase : Case {
    B costs[width*height];
    float ahead,speed,extent,offset,turn,elapsed;
    U routing,limit,initial,marks;
    Cell start,finish;
    explicit GridCase(U i):Case(i+8192) {
        auto next=[&]{seed=seed*1664525+1013904223;return seed>>8;};
        limit=i%5?254:next()%80+1;
        routing=next();initial=next()%4;marks=next();
        turn=(int(next()%67)-33)*.125f;elapsed=float(next()%8)*.05f;
        ahead=float(next()%24)*.5f;
        offset=(int(next()%9)-4)*.5f;
        speed=float(next()%8);
        extent=float(next()%16)+2.f;
        start=Point(2+next()%(width-4),2+next()%(height-4));
        finish=Point(2+next()%(width-4),2+next()%(height-4));
        for (auto& c:costs) c=next()%7?B(next()%24):B(254+next()%2);
        if (i%7==0) for (auto& c:costs) c=0;
    }
};
template<class Driver> int RunGrid(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        GridCase d(i);
        Driver driver(d);
        for (U j=0;j<7;++j) {
            driver.Step(d,j);
            driver.Snapshot(d);
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace navformation
