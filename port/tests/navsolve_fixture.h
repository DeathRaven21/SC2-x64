#pragma once
#include "navwave_fixture.h"
#include <algorithm>
#include <vector>

namespace navwave {
struct Search : Case {
    U num,extent;
    std::uint16_t w=width,h=height;
    std::vector<B> large;
    const B* Data() const { return large.empty()?bytes:large.data(); }
    Cell starts[3],lo,hi;
    explicit Search(U i) : Case(i) {
        // The original ray walker expects an origin-zero full grid.
        if (i%13>=2 && i%13<=6) origin={0,0};
        if (i>=8192) {
            w=i&4?107:43;
            h=i&4?43:107;
            origin={0,0};
            large.assign(unsigned(w)*h,255);
        }
        auto interior=[&] { return Point(origin.x+1+Next()%(w-2),origin.z+1+Next()%(h-2)); };
        goal=interior();
        if (Pack(goal)==~0u) ++goal.x;
        if (!large.empty()) goal=Point(i&8?w-3:2,i&16?h-3:2);
        num=i%4;
        for (U k=0;k<num;++k) {
            starts[k]=interior();
            if (!large.empty() && i%7) starts[k]=Point(i&8?2+k:w-3-k,i&16?2+k:h-3-k);
            if (!k) lo=hi=starts[k];
            lo.x=std::min(lo.x,starts[k].x);lo.z=std::min(lo.z,starts[k].z);
            hi.x=std::max(hi.x,starts[k].x);hi.z=std::max(hi.z,starts[k].z);
        }
        extent=Next()%26;
        if (!large.empty()) extent=64+Next()%77;
        auto data=large.empty()?bytes:large.data();
        for (unsigned z=1;z+1<h;++z) for (unsigned x=1;x+1<w;++x) {
            auto value=Next();
            data[z*w+x]=i%13==0?2:i%13==1?0:i%13==2?1:
                value%7==0?254+value%2:i%13<7?B(value%3==0?value%12:1):2+value%63;
        }
    }
};
template<class Solver> int SearchRun(int argc,char** argv) {
    _setmode(_fileno(stdout),_O_BINARY);
    U count=argc>1?U(std::atoi(argv[1])):1024;
    for (U i=0;i<count;++i) {
        Search d(i);
        Solver solver(d);
        for (unsigned k=0;k<6;++k) {
            int budget=k==0 && i%3==0?1:k==5?40000:int(d.Next()%(d.large.empty()?512:4200))+50;
            Out(i);Out(k);
            bool done=solver.Advance(budget,k<5 && i%8!=0);
            Out(done);Out(budget);
            solver.Dump();
            solver.Starts(d.num);
            if (done) break;
        }
    }
    return 0;
}
} // namespace navwave
