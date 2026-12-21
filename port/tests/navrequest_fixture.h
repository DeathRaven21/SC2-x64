#pragma once
#include "navsteer_fixture.h"

namespace navrequest {
using namespace navsteer;
struct Case : Data {
    B regions[width*height],directions[width*height];
    B region,routeFlags,renew,extra,type;
    bool useRegions,shortGrid,direct,adjust,preload,first,second,groupRoute,far;
    float target[2];
    explicit Case(U i):Data(i) {
        for (U k=0;k<width*height;++k) {
            regions[k]=i%7==0?255:i%7==1?1:Next()%5==0?255:B(Next()%4+1);
            directions[k]=i%9==1?0:Next()%31==1?0x10:0;
        }
        adjust=Next()%3!=1;preload=Next()%5!=1;
        useRegions=Next()%3!=1;shortGrid=Next()%2;direct=Next()%2;
        first=Next()%5==2;second=Next()%3==2;groupRoute=Next()%2;
        region=Next()%4+1;routeFlags=(Next()%3?4:0)|(Next()%2?0x40:0);
        renew=Next()%5==2?2:0;extra=B(Next());type=Next()%7!=1?2:1;
        target[0]=i%4==0 ? x:a.x+.25f;target[1]=i%4==0 ? z:a.z+.5f;
        far=Next()%6==0;
    }
};
template<class T> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):8192;
    for (U i=0;i<n;++i) {
        Case d(i);
        std::printf("%u",i);
        T t(d);
        t.Init(d);t.Snapshot(d);
        t.Reuse(d);t.Snapshot(d);
        t.Recheck(d);t.Snapshot(d);
        t.Apply(d);t.Snapshot(d);
        t.Delay(d);t.Snapshot(d);
        std::puts("");
    }
    return 0;
}
} // namespace navrequest
