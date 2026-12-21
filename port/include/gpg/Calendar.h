// Gregorian dates and microsecond time arithmetic used by the engine's
// timed mutexes. These are the Boost.Date_Time special-value encodings in
// this build. Time points count from Julian day 0, apart from FILETIME.
#pragma once
#include <cstdint>
#include <limits>

namespace gpg::calendar {

using DayNumber = std::uint32_t;
using Ticks = std::int64_t;
constexpr Ticks TicksPerSecond = 1000000;
constexpr Ticks TicksPerDay = 86400 * TicksPerSecond;
constexpr Ticks PosInfinity = (std::numeric_limits<Ticks>::max)();
constexpr Ticks NegInfinity = (std::numeric_limits<Ticks>::min)();
constexpr Ticks NotATime = PosInfinity - 1;
constexpr DayNumber LastDay = (std::numeric_limits<DayNumber>::max)();
constexpr DayNumber InvalidDay = LastDay - 1;

enum class Special : int { Invalid, NegativeInfinity, PositiveInfinity, Minimum, Maximum, Normal };
struct Date { std::uint16_t year, month, day; };

inline bool Infinite(Ticks t) { return t == NegInfinity || t == PosInfinity; } // 0x40cc00
inline bool IsSpecial(Ticks t) { return Infinite(t) || t == NotATime; }       // 0x40c370
inline bool IsSpecialDay(DayNumber d) { return d == 0 || d >= InvalidDay; }
inline Ticks Milliseconds(Ticks t) { return t / 1000; }                        // 0x40c350
Special Classify(Ticks t);                                                     // 0x40c3e0
Ticks SpecialDuration(Special tag);                                            // 0x40cfc0
DayNumber SpecialDayNumber(Special tag);                                       // 0x40d130
DayNumber SpecialDate(Special tag);                                            // 0x40eb90
Ticks SpecialTime(Special tag);                                                // 0x40ec40

std::uint16_t CheckedDay(std::uint16_t day);
std::uint16_t CheckedMonth(std::uint16_t month);
std::uint16_t CheckedYear(std::uint16_t year);
bool LeapYear(std::uint16_t year);                                             // 0x40d2b0
unsigned MonthLength(std::uint16_t year, std::uint16_t month);                 // 0x40d2f0
DayNumber JulianDay(Date date);                                                // 0x40d190
DayNumber CheckedDate(Date date);                                              // 0x40d380

Ticks Duration(int hours, int minutes, int seconds, Ticks fraction);           // 0x40c8d0
Ticks Subtract(Ticks first, Ticks second);                                     // 0x40c700
Ticks AddDayNumber(Ticks count, DayNumber day);                                // 0x40cc60
Ticks TimePoint(DayNumber day, Ticks timeOfDay);                               // 0x40ce30
std::uint64_t UnixMicroseconds(std::uint64_t fileTime);                        // 0x40bad0
Ticks UtcFromFileTime(std::uint64_t fileTime);                                 // 0x40bbb0
Ticks UtcNow();
std::uint32_t MillisecondsUntil(Ticks deadline, Ticks now);                    // 0x40c560

} // namespace gpg::calendar
