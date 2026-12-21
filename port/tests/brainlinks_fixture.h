#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace brainlinks {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }

template<class Runner> int Cases(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):1024;
    for (int i=0;i<n;++i) {
        U state=U(i)*977u+0x62f900;
        auto pick=[&] { state=1664525*state+1013904223; return state>>8; };
        Runner instance;
        // Null, shared and disjoint owners with existing weak references.
        U left=i%4,right=(i/4)%4,prior=pick()%4;
        instance.Copy(prior,left,right);
        auto removed=pick()&7;
        instance.Ring(removed);
        U fp=pick();
        if (i%7==0) fp=(fp&255)*257;
        instance.Footprint(fp);
        std::putchar('\n');
    }
    return 0;
}
} // namespace brainlinks
