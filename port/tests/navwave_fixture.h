#pragma once
#include "path_search.h"
#include <fcntl.h>
#include <io.h>

namespace navwave {
using namespace pathsearch;
inline void Out(U n) { std::fwrite(&n,4,1,stdout); }
struct Edge { std::uint16_t cost; B terrain; };
struct Case {
    U seed;
    B bytes[width*height];
    Cell origin,goal;
    Edge n,s,w,e;
    U current;
    U Next() { seed=seed*1664525+1013904223;return seed>>8; }
    explicit Case(U i) : seed(0xb47a90+7919*i) {
        origin=i%3?Point(0,0):Point(int(Next()%15)-7,int(Next()%17)-8);
        goal=Point(origin.x+1+Next()%(width-2),origin.z+1+Next()%(height-2));
        if (i%19==0) goal={-1,-1};
        for (U j=0;j<width*height;++j) {
            auto r=Next();
            bytes[j]=j<width || j%width==0 || j%width==width-1 || j>=width*(height-1)?255:
                i%5==0?1:i%5==1?254:r%4==0?254+r%2:r%6;
        }
        auto cost=[&]{return std::uint16_t(Next()%3==0?65535:Next());};
        auto edge=[&]()->Edge { return {cost(),B(i%7==0?1:Next())}; };
        n=edge();s=edge();w=edge();e=edge();
        current=cost();
    }
};
template<class Driver> int Run(int argc,char** argv) {
    _setmode(_fileno(stdout),_O_BINARY);
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        Case d(i);
        Driver solver(d);
        Out(i);
        solver.Calculate(d);
        for (U j=0;j<9;++j) {
            U n=j==0 ? i%4 : j==1 ? 1 : d.Next()%32;
            solver.Indices(j%3,n,i*71+j);
        }
        solver.Seed();
        solver.Dump();
    }
    return 0;
}
} // namespace navwave
