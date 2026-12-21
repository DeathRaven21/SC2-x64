#pragma once
#include "path_search.h"

namespace pathregion {
using namespace pathsearch;
enum Op { Clamp,Interior,Adjacent,Around,OnLine,Rect,Radius,Any,ToRegion,Both,Landing,End };
template<class Driver> int Run(int argc,char** argv) {
    for (U i=0,n=argc>1?U(std::atoi(argv[1])):4096;i<n;++i) {
        Input q(i),costs(i+55);
        B region=i%3==0?255:i%3==1?q.cost[(q.p.z-q.origin.z)*width+q.p.x-q.origin.x]:q.limit;
        B exclude=i%7?q.cost[q.seed%(width*height)]:255;
        Driver d(q,costs);
        std::printf("%u",i);
        for (int k=0;k<End;++k) {
            auto op=Op(k);
            auto out=op==ToRegion?q.p:op>=Any?q.a:q.out;
            auto other=op==Both?q.p:q.b;
            auto found=d.Test(op,out,other,region,exclude,i%17==1?5:0);
            std::printf(" %u:%x:%x",U(found),Pack(out),Pack(other));
        }
        std::puts("");
    }
    return 0;
}
} // namespace pathregion
