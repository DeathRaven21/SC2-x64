#include "ResourceClock.h"

namespace Moho {
using namespace gpg::calendar;

Ticks ResourceTime::Epoch() { return Midnight(CheckedDate({1970,1,1})); }
Ticks ResourceTime::Midnight(DayNumber day) { return TimePoint(day,0); }
Ticks ResourceTime::Seconds(int count) {
    // The original negates before widening. INT_MIN wraps to itself.
    return count<0 ? Ticks(int32_t(0u-uint32_t(count)))*-TicksPerSecond
                   : Ticks(count)*TicksPerSecond;
}
Ticks ResourceTime::Microseconds(Ticks count) {
    // Preserve the intermediate multiplication and signed division.
    return Ticks(uint64_t(count)*TicksPerSecond)/TicksPerSecond;
}
Ticks ResourceTime::Add(Ticks a,Ticks b) {
    if (a==NotATime || b==NotATime ||
        (a==NegInfinity && b==PosInfinity) || (a==PosInfinity && b==NegInfinity))
        return NotATime;
    if (Infinite(a)) return a;
    if (Infinite(b)) return b;
    return Ticks(uint64_t(a)+uint64_t(b));
}

ResourceTime ResourceTime::FromUTC(Ticks utc) {
    auto delta=Subtract(utc,Epoch());
    return {int32_t(WholeSeconds(delta)),int32_t(Fraction(delta)*1000)};
}
ResourceTime ResourceTime::Now() { return FromUTC(UtcNow()); }
Ticks ResourceTime::ToUTC() const {
    auto time=Add(Epoch(),Seconds(int32_t(seconds)));
    return Add(time,Microseconds(int32_t(uint32_t(nanos)+500u)/1000));
}
} // namespace Moho
