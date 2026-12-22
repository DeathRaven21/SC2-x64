#pragma once
#include "path_search.h"

namespace navowners {
using namespace pathsearch;
inline void Out(U n) { std::printf(" %x",n); }
template<class T> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<n;++i) {
        Input d(i);
        std::printf("%u",i);
        T t(d);
        t.Snapshot();
        if (i%3) t.Add(9,d.a);
        if (i%2) t.Add(3,d.b);
        t.Points(d,i%8);
        t.Assign(d.Next(),i%3!=0,i%5==0);
        t.Snapshot();
        t.Clear();
        t.Snapshot();
        t.Release();
        std::puts("");
    }
    return 0;
}
} // namespace navowners
