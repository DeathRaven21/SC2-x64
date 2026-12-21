#pragma once
#include "scm_fixture.h"
#include <algorithm>
#include <array>
#include <memory>

namespace posevectors {
using namespace scmtest;
inline U Count() { return 2+trial%8; }
inline U Message(U index) { return (0x81234567u+trial*96179+index*83); }
inline void Emit(U value) { std::printf("%08x ",value); }

template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])) : 128;
    Driver d;
    for (trial=0;trial<n;++trial) {
        Generate(trial);
        d.Skeleton();
        for (U kind=0;kind<4;++kind) d.Vector(kind);
        std::puts("");
    }
    return 0;
}
} // namespace posevectors
