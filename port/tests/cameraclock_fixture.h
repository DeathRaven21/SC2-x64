#pragma once
#include "float_fixture.h"

namespace camclock {
using U=std::uint32_t;
using floats::Print;
inline void Check(bool v) { if (!v) std::abort(); }

template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    const U count=argc>1?U(std::atoi(argv[1])):2048;
    floats::Random random{0x9b97b0};
    for (U i=0;i<count;++i) {
        const int tick=i%5?int(random.Next()):int(i)-750;
        const float fraction=i%3 ? float(int(random.Next()%127)-8)/99.f : 0;
        d.Set(tick,fraction,i%7!=0);
        Print(d.Time(i%2));
        Print(d.Time(1));
        Print(d.Time(0));
        std::putchar('\n');
    }
    return 0;
}
} // namespace camclock
