#pragma once
#include "float_fixture.h"
#include <algorithm>

namespace voicetables {
using U=std::uint32_t;
using floats::Print;
inline unsigned trial;
inline void Check(bool ok) {
    if (!ok) { std::fprintf(stderr,"voice table trial %u\n",trial);std::abort(); }
}
inline U Flags(U seed) {
    return (seed&1)|((seed&2)<<7)|((seed&4)<<14)|((seed&8)<<21);
}
template<class Driver> int Run(int argc,char** argv) {
    unsigned count=argc>1?std::atoi(argv[1]):512;
    floats::Random rng{0xa9bd20};
    for (trial=0;trial<count;++trial) {
        Driver host;
        Print(trial);
        for (U j=0;j<72;++j) {
            U uid=(rng.Next()%37)*0x92921883u;
            host.Insert(uid,rng.Next(),j%4);
            if (j%18==17) {
                host.Trace();
                U a=rng.Next()%(host.Size()+1),b=rng.Next()%(host.Size()+1);
                host.Erase(std::min(a,b),std::max(a,b));
                host.Trace();
            }
        }
        host.Erase(0,host.Size());
        host.Trace();
        for (U j=0;j<12;++j) host.Insert(j^trial,j,0);
        std::putchar('\n');
    }
    Driver::Limits();
    return 0;
}
} // namespace voicetables
