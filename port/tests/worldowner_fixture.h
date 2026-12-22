#pragma once
#include "float_fixture.h"
#include "../include/gpg/Rect.h"

namespace worldowner {
using U=unsigned;
using Rect=gpg::Rect2i;
using floats::Print;
inline U trial;
inline void Check(bool ok,U line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"trial %u line %u\n",trial,line);
        std::abort();
    }
}
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):1024;
    Driver::Lifecycle();
    floats::Random random{0xa970c0};
    for (trial=0;trial<n;++trial) {
        Driver world;
        world.Initial();
        if (trial&1) world.Map(2<<(trial%4),2<<((trial/5)%4));
        for (U i=0;i<trial%17;++i) {
            int x=int(random.Next()%16)-4,z=int(random.Next()%16)-4;
            world.Add({x,z,x+int(i%7),z+int(i%5)});
        }
        world.Trace();
        std::putchar('\n');
    }
    Driver::Limit();
    return 0;
}
} // namespace worldowner
