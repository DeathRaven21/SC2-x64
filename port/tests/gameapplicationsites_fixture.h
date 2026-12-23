#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace appsites {
using U=std::uint32_t;
inline U trial;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"site list %u line %d\n",trial,line);std::abort(); }
}
inline void Show(U id) { std::printf(" %x",id); }
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    T::Verify();
    for (trial=0;trial<count;++trial) {
        T destination;
        auto size=trial%8;
        for (U i=0;i<size;++i) destination.Push(0xffffffff-i);
        {
            T source;
            auto total=(trial*67)%43;
            for (U i=0;i<total;++i) source.Push((trial+i%13)*0x5984fa3b);
            source.Dump();
            for (U step=0;step<3;++step) {
                auto first=step?((trial+step)*7)%(total+1):0;
                auto last=step?first+(trial*17+step)%(total+1-first):total;
                auto at=(trial*19+step)%(size+1);
                destination.Copy(at,source,first,last,step==1);
                size+=last-first;
            }
            source.Dump();
        }
        destination.Dump();
        std::putchar('\n');
    }
    return 0;
}
} // namespace appsites
