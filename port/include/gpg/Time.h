// gpg timing: literal 64-bit port of exe 0xb81330 .. 0xb81690. Names are descriptive (the exe has none).
// Times are counts of the performance counter ("ticks").
// Floating point: the originals compute on the x87 stack; the port uses double steps, which is the same arithmetic
// when the x87 precision is 53 bits (the MSVC runtime's setting; see the README's open question about Direct3D).
#pragma once
#include <cstdint>

namespace gpg { namespace time {

extern int64_t gFrequency;        // 0x18ca790: counts per second, read on first use
extern float gSecondsPerTick;     // 0x18ca78c
extern int64_t gLastTicks;        // 0x18ca798: last value handed out

// 0xb81330: the counter, never going backwards (a reading below the last one becomes last + 1).
int64_t GetTicks();
// 0xb81410 (stack = ticks; result in st(0)): ticks * gSecondsPerTick * 1000.
double TicksToMilliseconds(int64_t ticks);
// 0xb81450 (stack = ticks)
int64_t TicksToMicroseconds(int64_t ticks);
// 0xb814e0 (stack = seconds): no caller in the exe.
int64_t SecondsToTicks(float seconds);
// 0xb81520 (stack = milliseconds)
int64_t MillisecondsToTicks(float milliseconds);
// 0xb81560 (stack = microseconds)
int64_t MicrosecondsToTicks(int64_t microseconds);

// 0xb81600 / 0xb81610 (esi = this): start; 0xb81620 (esi = this): ticks since the start.
struct Timer {
    int64_t mStart;
    void Reset() { mStart = GetTicks(); }
    int64_t ElapsedTicks() const { return int64_t(uint64_t(GetTicks())-uint64_t(mStart)); }
    int64_t ElapsedMicroseconds() const;                                    // 0x4b06c0
    double ElapsedSeconds() const;                                          // 0x4cfbb0
};
// 0xb81630: ticks since the previous call of this function (0x18cef88 holds the previous reading).
int64_t TicksSinceLastCall();
// 0xb81660: the reading taken the first time this is called.
const int64_t* GetStartTicks();

} } // namespace gpg::time
