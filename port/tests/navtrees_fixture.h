#pragma once
#include "path_search.h"
#include <initializer_list>

namespace navtrees {
using namespace pathsearch;
inline void Out(U n) { std::printf(" %x",n); }
template<class T> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<n;++i) {
        U seed=i+0xb4ec50;
        auto next=[&] {seed=seed*1664525u+1013904223;return seed;};
        std::printf("%u",i);
        for (bool obstacle:{false,true}) {
            T map(obstacle);
            map.Edges();
            for (U j=0;j<24;++j) {
                U key=(next()>>24)%10;
                if (j%6==0) key=~0u;
                if (j%7==1) key^=0x80000000u;
                if (j==15 && i%2) map.Clear();
                else if (j%3) map.Insert(key,next());
                else map.Find(key,j%2);
                map.Edges();
            }
            map.Finish(i%2);
        }
        std::puts("");
    }
    return 0;
}
} // namespace navtrees
