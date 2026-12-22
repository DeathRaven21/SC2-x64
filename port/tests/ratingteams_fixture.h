#pragma once
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace ratingteams {
using U=unsigned;
inline U Bits(float f) {
    U u;
    std::memcpy(&u,&f,4);
    return u;
}
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"team check %d\n",line);std::abort(); }
}
inline void Show(int k,U v,int n) {
    std::printf(" %d.%x.%d",k,v,n);
}
template<class Driver>
int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):128;
    U seed=31337;
    auto next=[&] { return seed=seed*1664525+1013904223; };
    for (U i=0;i<count;++i) {
        Driver d(i&1);
        std::printf("%u",i);
        U n=8+i%37;
        for (U j=0;j<n;++j) {
            int key=int((next()>>8)%19)-9;
            if (i%5==0) key=int(j);
            else if (i%5==1) key=-int(j);
            else if (i%5==2) key=int(j%6);
            else if (i%5==3 && j%7==2) key=j&1?2147483647:-2147483647-1;
            float v=float(int(next()%160000)-80000)/16.f;
            if (j%3) std::printf(" I%u",d.Insert(key,v,j+1));
            else d.Add(key,v);
            d.Find(key);
        }
        d.Find(5221);
        d.Snapshot();
        for (U r=0;r<3;++r) {
            U size=d.Size();
            U first=next()%(size+1),last=next()%(size+1);
            if (first>last) std::swap(first,last);
            d.Erase(first,last);
            d.Snapshot();
            d.Add(int(next()%7),float(i));
        }
        if (i%3==1) d.Erase(0,d.Size());
        d.Snapshot();
        std::putchar('\n');
    }
    return 0;
}
} // namespace ratingteams
