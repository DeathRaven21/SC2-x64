#pragma once
#include "path_search.h"
namespace navslotfit {
using namespace pathsearch;
inline void Out(U x) { std::printf("%x,",x); }
constexpr U count=24;
struct Trial : Input {
    float heading,gap,span,shift;
    float offsets[count][2]{};
    U n,rows;
    bool grid,force;
    explicit Trial(U i) : Input(i) {
        n=i%59?1+Next()%count:0;
        origin={};
        p=Point(4+Next()%17,4+Next()%13);
        grid=i%19!=0;
        force=i&1;
        heading=i%7?(int(Next()%241)-120)*.03125f:0.f;
        gap=float(Next()%13)*.25f;
        span=float(Next()%15)*.25f;
        shift=i%3?(int(Next()%32)-16)*.25f:0.f;
        rows=Next()%5;
        for (U k=0;k<n;++k) {
            int x=int(k%6+1)*(k%12<6?1:-1);
            offsets[k][0]=x*(i%2?2.25f:1.f);
            offsets[k][1]=float(int(k/12)*5-3);
            if (i%5==0) {
                offsets[k][0]=(int(Next()%217)-108)*.125f;
                offsets[k][1]=(int(Next()%217)-108)*.125f;
            }
        }
    }
};
template<class Driver> int Run(int argc,char** argv) {
    U cases=argc>1?std::atoi(argv[1]):4096;
    for (U i=0;i<cases;++i) {
        Trial d(i);
        std::printf("%u ",i);
        Driver t(d);
        t.Check(d);
        t.Place(d.force);
        t.Place(!d.force);
        std::puts("");
    }
    return 0;
}
} // namespace navslotfit
