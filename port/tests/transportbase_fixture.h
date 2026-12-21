#pragma once
#include "float_fixture.h"
#include <array>
#include <cstdlib>

namespace transportbase {
using U=std::uint32_t;
using floats::Print;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr U capacity=8;
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])):1024;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        d.Bind(i);
        d.Events(i);
        d.Storage(i);
        std::putchar('\n');
    }
    return 0;
}
} // namespace transportbase