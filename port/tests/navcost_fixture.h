#pragma once
#include "path_search.h"

namespace navcost {
using namespace pathsearch;
template<class T> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):4096;
    for (U i=0;i<n;++i) {
        T t;
        U state=i*9817u+12345u;
        auto next=[&]() { state=1664525u*state+1013904223u;return state>>8; };
        auto cell=[&]() { auto x=next();return Point(int(x),int(next())); };
        auto origin=cell();
        auto id=next();
        U count=i%17;
        for (U k=0;k<count;++k) {
            auto p=cell();
            U key=id^(k*0x9e3779b9u);
            U cost=next()&0xffff;
            if (i%7==0) p=origin;
            if (i%5==0) cost|=0x8000;
            if (i%13==0) {p=Point(-1,-1);cost=50;}
            if (i%9==0) cost=k&1 ? 0x7fff:0x8000;
            if (i%11==0) {p=Point(k&1 ? 1:-1,0);cost=k*2;origin=Point(0,0);}
            t.Add(key,p,cost);
        }
        std::printf("%u",i);
        for (U k=0;k<8;++k) {
            auto p=k%2 ? cell():origin;
            auto key=k==0 ? id:(k==1 ? id^0x9e3779b9u:next());
            std::printf(" %x",t.Get(key,p));
        }
        std::printf(" %x\n",t.DropLast());
    }
    return 0;
}
} // namespace navcost
