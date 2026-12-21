#pragma once
#include "gpg/Calendar.h"

namespace Moho {

// The prefetch worker mixes Boost xtime (Unix seconds and nanoseconds)
// with microsecond UTC time points measured from Julian day zero.
struct ResourceTime {
    using Ticks=gpg::calendar::Ticks;
    Ticks seconds;
    std::int32_t nanos;
    static ResourceTime FromUTC(Ticks);                                       // 0x4dcf90
    static ResourceTime Now();                                                // 0x4dcff0
    Ticks ToUTC() const;                                                      // 0x4dca10

    static Ticks Epoch();                                                     // 0x4dcec0
    static Ticks Midnight(gpg::calendar::DayNumber);                          // 0x4dcbc0
    static Ticks Add(Ticks,Ticks);                                            // 0x4dcc20, 0x4dcda0
    static Ticks Seconds(int);                                                // 0x4dce80
    static Ticks Microseconds(Ticks);                                         // 0x4dc9c0
    static Ticks WholeSeconds(Ticks t) { return t/1000000; }                  // 0x4dcf50
    static Ticks Fraction(Ticks t) { return t%1000000; }                      // 0x4dcf70
};

} // namespace Moho
