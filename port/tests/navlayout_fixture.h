#pragma once
#include "path_search.h"

namespace navlayout {
using namespace pathsearch;
constexpr U capacity=144;
inline void Out(U n) { std::printf("%x,",n); }
struct Case {
    U count,flags;
    float gap;
    U sizes[capacity];
    float x[capacity],z[capacity],speed[capacity],dir[capacity];
    float angle,leader[2],forward[2],travel;
    U motion;
    explicit Case(U i) {
        U seed=0xb382a0+7919*i;
        auto next=[&]{ seed=seed*1664525+1013904223;return seed>>8; };
        count=(i%3?next()%capacity:next()%8)+1;
        flags=next()&31;
        gap=(i%5?1.5f:float(next()%32)*.125f);
        for (U j=0;j<count;++j) {
            sizes[j]=i%7==4?1:(i%7==0?5:1+next()%(i%3==1?4:24));
        }
        auto rnd=[&]{return (int(next()%321)-160)*.125f;};
        angle=rnd()*.2f;
        if (i%7==0) angle=(int(i%9)-4)*.785398185f;
        leader[0]=rnd();leader[1]=rnd();
        forward[0]=i%11?rnd():leader[0];forward[1]=i%11?rnd():leader[1];
        travel=float(next()%8);motion=next()&3;
        for (U j=0;j<count;++j) {
            x[j]=rnd();z[j]=rnd();speed[j]=float(next()%12);dir[j]=rnd();
        }
    }
};
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        Case d(i);
        Driver driver;
        driver.Rows(d);
        std::putchar('\n');
    }
    return 0;
}
} // namespace navlayout
