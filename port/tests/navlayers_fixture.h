#pragma once
#include "path_search.h"
#include <initializer_list>

namespace navlayers {
using namespace pathsearch;
inline void Out(U n) { std::printf(" %x",n); }
template<class T> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        U seed=i+0xb4f0b0u;
        auto next=[&](){seed=1664525*seed+1013904223;return seed>>8;};
        for (bool costs:{false,true}) {
            T list(costs);
            list.Dump();
            for (U j=0;j<10;++j) {
                if (j==5 && i%2) list.Clear(i%3==1);
                else if (j==8) list.Pop(list.Size()?next()%(list.Size()+1):0);
                else list.Resize(next()%24,next()%4);
                list.Dump();
            }
            list.Finish(i%2);
        }
        std::puts("");
    }
    return 0;
}
} // namespace navlayers
