#pragma once
#include "cmdpath_fixture.h"

namespace cmdpath {
struct Pair {
    std::int16_t x,z;
    Pair(int x=0,int z=0) : x(std::int16_t(x)),z(std::int16_t(z)) {}
};
inline void Result(bool ok,Pair from,Pair to) {
    Show(ok);Show(H(from.x)|(U(H(from.z))<<16));Show(H(to.x)|(U(H(to.z))<<16));
}
template<class T> int Pairs(int argc,char** argv) {
    Data d;
    T test;
    U seed=0x529208;
    auto next=[&] { seed=1664525*seed+1013904223;return seed>>8; };
    for (int i=0;i<(argc>1?std::atoi(argv[1]):256);++i) {
        d.type=U(i%7);d.limit=i%4?B(next()):254;
        d.originX=int(next()%17)-8;d.originZ=int(next()%9)-4;
        auto* region=d.regions[d.type];
        auto* cost=d.costs[d.type];
        for (U z=0;z<height;++z) for (U x=0;x<width;++x) {
            U k=z*width+x;
            bool blocked=x==0 || z==0 || x==width-1 || z==height-1 || i%19==0 || next()%5==0;
            region[k]=blocked ? 255:(x<7?1:2);
            cost[k]=blocked ? 255:B(next()%255);
        }
        auto point=[&] { return Pair(d.originX+int(next()%(width+6))-3,
                                     d.originZ+int(next()%(height+6))-3); };
        Pair from=point();
        Pair to(d.originX+int(next()%width),d.originZ+int(next()%height));
        if (i%11==0) from=to;
        if (i%13==0) from=Pair(-1,-1);
        test.Adjust(d,from,to,next()%24,i%9==0);
        std::puts("");
    }
    return 0;
}
} // namespace cmdpath
