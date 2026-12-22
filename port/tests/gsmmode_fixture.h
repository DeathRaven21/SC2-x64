#pragma once
#include <cstdio>
#include <cstdlib>

namespace gsmmode {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
template<class Probe> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    U state=0x88aac34d;
    auto next=[&] { return state=1664525*state+1013904223; };
    for (U i=0;i<count;++i) {
        U initial=i%5;
        Probe probe(initial);
        std::printf("%u",i);
        for (U j=0;j<12;++j) {
            if (j==6 || (!j && i&8)) probe.Activate();
            U random=next();
            U mode=j%4==0?probe.Mode():j%4==1?(random>>9)%4:j%4==2?~0u:random;
            probe.Set(mode,(random>>20)&1);
            std::printf(" %u",probe.Mode());
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmmode
