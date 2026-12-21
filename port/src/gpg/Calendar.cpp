#include "gpg/Calendar.h"
#include <chrono>
#include <ctime>
#include <stdexcept>

namespace gpg::calendar {

using U64 = std::uint64_t;

Special Classify(Ticks t) {
    if (t == NotATime) return Special::Invalid;
    if (t == NegInfinity) return Special::NegativeInfinity;
    if (t == PosInfinity) return Special::PositiveInfinity;
    return Special::Normal;
}

Ticks SpecialDuration(Special tag) {
    switch (tag) {
    case Special::NegativeInfinity: return NegInfinity;
    case Special::PositiveInfinity: return PosInfinity;
    case Special::Minimum: return NegInfinity + 1;
    case Special::Maximum: return PosInfinity - 2;
    default: return NotATime;
    }
}

DayNumber SpecialDayNumber(Special tag) {
    switch (tag) {
    case Special::NegativeInfinity: return 0;
    case Special::PositiveInfinity: return LastDay;
    case Special::Minimum: return 1;
    case Special::Maximum: return LastDay - 2;
    default: return InvalidDay;
    }
}

DayNumber SpecialDate(Special tag) {
    if (tag == Special::Minimum) return CheckedDate({1400, 1, 1});
    if (tag == Special::Maximum) return CheckedDate({9999, 12, 31});
    return SpecialDayNumber(tag);
}

Ticks SpecialTime(Special tag) {
    if (tag == Special::Minimum) return TimePoint(SpecialDate(tag), 0);
    if (tag == Special::Maximum) return TimePoint(SpecialDate(tag), TicksPerDay - 1);
    return TimePoint(SpecialDayNumber(tag), SpecialDuration(tag));
}

std::uint16_t CheckedDay(std::uint16_t day) {                           // 0x40da50
    if (day < 1 || day > 31) throw std::out_of_range("Day of month value is out of range 1..31");
    return day;
}

std::uint16_t CheckedMonth(std::uint16_t month) {                       // 0x40e110
    if (month < 1 || month > 12) throw std::out_of_range("Month number is out of range 1..12");
    return month;
}

std::uint16_t CheckedYear(std::uint16_t year) {                         // 0x40eae0, 0x40eb20
    if (year < 1400 || year > 10000) throw std::out_of_range("Year is out of valid range: 1400..10000");
    return year;
}

bool LeapYear(std::uint16_t year) {
    return (year & 3) == 0 && (year % 100 != 0 || year % 400 == 0);
}

unsigned MonthLength(std::uint16_t year, std::uint16_t month) {
    switch (month) {
    case 2: return LeapYear(year) ? 29 : 28;
    case 4: case 6: case 9: case 11: return 30;
    default: return 31;
    }
}

DayNumber JulianDay(Date date) {
    const int shift = (14 - date.month) / 12;
    const unsigned y = std::uint16_t(date.year - shift + 4800);
    const unsigned m = std::uint16_t(date.month - 3 + 12 * shift);
    return (153 * m + 2) / 5 + y / 400 - y / 100 + date.day + 365 * y - 32045 + y / 4;
}

DayNumber CheckedDate(Date date) {
    // 0x40bbb0 constructs each bounded field before the combined date.
    CheckedDay(date.day);
    CheckedMonth(date.month);
    CheckedYear(date.year);
    auto result = JulianDay(date);
    if (date.day > MonthLength(date.year, date.month))
        throw std::out_of_range("Day of month is not valid for year");
    return result;
}

Ticks Duration(int hours, int minutes, int seconds, Ticks fraction) {
    // One negative component applies to the whole duration. The x86 NEG
    // instructions operate at the original component widths before widening.
    const bool negative = hours < 0 || minutes < 0 || seconds < 0 || fraction < 0;
    auto magnitude = [](int v) { return U64(v < 0 ? int(0u - unsigned(v)) : v); };
    U64 result = (magnitude(hours) * 60 + magnitude(minutes)) * 60 + magnitude(seconds);
    result = result * TicksPerSecond + (fraction < 0 ? U64(0) - U64(fraction) : U64(fraction));
    return Ticks(negative ? U64(0) - result : result);
}

Ticks Subtract(Ticks first, Ticks second) {                             // also 0x40c470
    if (first == NotATime || second == NotATime || (first == second && Infinite(first)))
        return NotATime;
    if (Infinite(first)) return first;
    if (second == PosInfinity) return NegInfinity;
    if (second == NegInfinity) return PosInfinity;
    return Ticks(U64(first) - U64(second));
}

Ticks AddDayNumber(Ticks count, DayNumber day) {
    if (count == NotATime || day == InvalidDay ||
        (count == PosInfinity && !day) || (count == NegInfinity && day == LastDay))
        return NotATime;
    if (Infinite(count)) return count;
    if (day == LastDay) return PosInfinity;
    if (!day) return NegInfinity;
    return Ticks(U64(count) + day);
}

Ticks TimePoint(DayNumber day, Ticks timeOfDay) {
    if (IsSpecialDay(day) || IsSpecial(timeOfDay)) return AddDayNumber(timeOfDay, day);
    return Ticks(U64(day) * TicksPerDay + U64(timeOfDay));
}

constexpr U64 UnixEpochFileTime = 116444736000000000ULL;
U64 UnixMicroseconds(U64 fileTime) {
    // The image performs an unsigned subtraction and division.
    return (fileTime - UnixEpochFileTime) / 10;
}

Ticks UtcFromFileTime(U64 fileTime) {
    const U64 us = UnixMicroseconds(fileTime);
    const std::time_t seconds = std::time_t(us / TicksPerSecond);
    std::tm utc{};
#if defined(_WIN32)
    const bool valid = ::gmtime_s(&utc, &seconds) == 0;
#else
    const bool valid = ::gmtime_r(&seconds, &utc) != nullptr;
#endif
    if (!valid) throw std::runtime_error("could not convert calendar time to UTC time"); // 0x40c1b0
    const auto day = CheckedDate({std::uint16_t(utc.tm_year + 1900), std::uint16_t(utc.tm_mon + 1),
                                  std::uint16_t(utc.tm_mday)});
    return TimePoint(day, Duration(utc.tm_hour, utc.tm_min, utc.tm_sec, us % TicksPerSecond));
}

Ticks UtcNow() {
    using namespace std::chrono;
    const auto elapsed = system_clock::now().time_since_epoch();
    return UtcFromFileTime(UnixEpochFileTime + U64(duration_cast<microseconds>(elapsed).count()) * 10);
}

std::uint32_t MillisecondsUntil(Ticks deadline, Ticks now) {
    if (deadline == PosInfinity) return 0xffffffffu;
    if (deadline <= now) return 0;
    // The extra millisecond is added even at exact millisecond boundaries.
    return std::uint32_t(Milliseconds(Subtract(deadline, now))) + 1;
}

} // namespace gpg::calendar
