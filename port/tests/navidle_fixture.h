#pragma once
#include "navregistry_fixture.h"

namespace navidle {
using namespace navregistry;
template<class T> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        Trial d(i);
        std::printf("%u ",i);
        T pool(i%5==2 ? 12:0);
        pool.Dump();
        for (U j=0;j<d.n;++j) {
            pool.Add(d.at[j],d.data[j],j%2);
            pool.Dump();
        }
        if (d.n>5) pool.Erase(1,d.n-2);
        pool.Dump();
        pool.Pop();
        pool.Dump();
        pool.Clear();
        pool.Dump();
        std::putchar('\n');
    }
    T::Limits();
    return 0;
}
} // namespace navidle
