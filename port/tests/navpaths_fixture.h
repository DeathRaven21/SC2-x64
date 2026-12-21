#pragma once
#include "path_search.h"
#include <initializer_list>

namespace navpaths {
using namespace pathsearch;
inline void Out(U n) { std::printf("%x,",n); }
struct Request {
    U type,id;
    float x,z,delay;
    Cell start;
};
struct Case {
    Request req[6];
    B costs[width*height],regions[width*height];
    U seed,hold;
    Cell check;
    bool region;
    explicit Case(U i) : seed(0xb4dcd0+7919*i) {
        auto next=[&]{ seed=seed*1664525+1013904223;return seed>>8; };
        hold=next();
        check=Point(int(next()%7)+4,int(next()%6)+5);
        region=next()&1;
        for (auto& b:costs) b=i%15==0?255:next()%6==0?254:next()%20;
        for (auto& b:regions) b=i%11==0?255:next()%5?next()%3:255;
        // The original restore path expects the first slot to be 1.
        // Later requests can name occupied and recycled slots.
        for (auto& r:req) {
            r.type=next()%2;
            r.id=1+next()%3;
            if (&r==req) r.id=1;
            r.x=(int(next()%248)-24)*.125f;
            r.z=(int(next()%200)-16)*.125f;
            r.delay=(int(next()%3000)-500)*.125f;
            r.start=Point(next()%width,next()%height);
        }
    }
};

template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        Case d(i);
        Driver world;
        world.Setup(d);
        for (U j=0;j<6;++j) {
            world.RequestRoute(d.req[j],j%3==0,d.hold>>j&1);
            world.Dump();
            if (j==2 || j==4) {
                world.Sweep(j);
                world.Dump();
            }
        }
        world.Block(d.check);
        world.Clear();
        std::putchar('\n');
    }
    return 0;
}
} // namespace navpaths
