#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace visibleindex {
using U=std::uint32_t;
inline U trial;
inline void Check(bool ok,U line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"trial %u line %u\n",trial,line);
        std::abort();
    }
}
inline void Item(U id,U target) { std::printf(" %08x:%u",id,target); }
inline void Inserted(bool added,U target) { std::printf(" %u.%u",added,target); }
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):1024;
    for (trial=0;trial<n;++trial) {
        Driver index;
        std::printf("%u",trial);
        U state=trial^0xa90a20;
        auto next=[&] { return state=state*1664525+1013904223; };
        for (U round=0;round<3;++round) {
            for (U i=0;i<17;++i) {
                U key=trial%3==0?i:trial%3==1?16-i:next()%20;
                if (key&1) key=~key;
                index.Add(key,next()%9);
            }
            index.Trace();
            U count=index.Size();
            if (count) {
                U i=next()%count;
                index.Erase(i);
                --count;
            }
            U start=next()%(count+1);
            index.Remove(start,start+next()%(count+1-start));
            index.Trace();
        }
        index.Remove(0,index.Size());
        index.Trace();
        index.Add(0,0);
        index.Add(0,4);
        index.Trace();
        std::putchar('\n');
    }
    Driver::Limit();
    return 0;
}
} // namespace visibleindex
