#include "gpg/Calendar.h"
#include "calendar_fixture.h"
#include <stdexcept>

namespace cal = gpg::calendar;
static void Prepare() {
    Check(cal::TicksPerSecond == 1000000);
    Check(cal::UtcNow() > cal::TimePoint(2440588, 0));
}
static void Messages() {
    for (cal::Date date : {cal::Date{2000,1,0}, {2000,13,1}, {1399,1,1}, {1900,2,29}}) {
        try { cal::CheckedDate(date); Check(false); }
        catch (const std::out_of_range& e) { std::puts(e.what()); }
    }
    for (cal::Date date : {cal::Date{2000,1,32}, {2000,0,1}, {10001,1,1}, {2001,4,31}}) {
        try { cal::CheckedDate(date); Check(false); }
        catch (const std::out_of_range&) {}
    }
}
static void Specials(int tag) {
    auto v = cal::Special(tag);
    Print(cal::SpecialDuration(v));
    Print(cal::SpecialDayNumber(v));
    Print(cal::SpecialDate(v));
    Print(cal::SpecialTime(v));
}
static void Difference(Tick a, Tick b) {
    Print((a < b) + 2u * (a <= b));
    Print(unsigned(cal::Classify(a)));
    Print(unsigned(cal::IsSpecial(a)) + 2u * cal::Infinite(a) +
          4u * (a == cal::NotATime) + 8u * (a == cal::PosInfinity) + 16u * (a == cal::NegInfinity));
    Print(cal::Subtract(a, b));
    Print(cal::Milliseconds(a));
}
static void Combine(U day, Tick ticks) {
    Print(cal::AddDayNumber(ticks, day));
    Print(cal::TimePoint(day, ticks));
}
static void Parts(int h, int m, int s, Tick us) { Print(cal::Duration(h,m,s,us)); }
static Wide UnixUs(Wide ft) { return cal::UnixMicroseconds(ft); }

static void CheckDate(Small y, Small m, U choice) {
    U length = cal::MonthLength(y, m);
    Small day = Small(choice ? (choice % length + 1) : length);
    Check(cal::CheckedDay(day) == day && cal::CheckedMonth(m) == m && cal::CheckedYear(y) == y);
    auto value = cal::CheckedDate({y, m, day});
    Check(value == cal::JulianDay({y, m, day}));
    Print(value | Wide(length) << 32 | Wide(cal::LeapYear(y)) << 40);
}
static Tick Clock(Wide ft) {
    Tick value = cal::UtcFromFileTime(ft);
    Print(value);
    Print(UnixUs(ft));
    return value;
}
static void Wait(Tick deadline, Tick now) { Print(cal::MillisecondsUntil(deadline, now)); }
#include "calendar_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? std::atoi(argv[1]) : 8601); }
