// See include/gpg/Time.h.
#include "gpg/Time.h"
#include "gpg/Platform.h"
#include <atomic>

namespace gpg { namespace time {

int64_t gFrequency = 0;
float gSecondsPerTick = 0.0f;
int64_t gLastTicks = 0;
static std::atomic<int64_t>& Last() { return *reinterpret_cast<std::atomic<int64_t>*>(&gLastTicks); }

// The block every conversion function starts with.
static void EnsureFrequency() {
    if (gFrequency == 0) {
        PLAT_QueryPerformanceFrequency(&gFrequency);
        gSecondsPerTick = static_cast<float>(1.0 / static_cast<double>(gFrequency));
    }
}

// 0xb81330: lock cmpxchg8b loop on 0x18ca798.
int64_t GetTicks() {
    int64_t now;
    PLAT_QueryPerformanceCounter(&now);
    for (;;) {
        int64_t last = Last().load();
        if (now < last) now = last + 1;
        if (Last().compare_exchange_strong(last, now)) return now;
    }
}

// 0xb81410
double TicksToMilliseconds(int64_t ticks) {
    EnsureFrequency();
    double v = static_cast<double>(ticks) * static_cast<double>(gSecondsPerTick);
    return v * 1000.0;
}

// 0xb81450: whole seconds and the rest separately, so the multiplication cannot overflow.
int64_t TicksToMicroseconds(int64_t ticks) {
    EnsureFrequency();
    int64_t q = ticks / gFrequency, r = ticks % gFrequency;
    return r * 1000000 / gFrequency + q * 1000000;
}

// 0xb814e0
int64_t SecondsToTicks(float seconds) {
    EnsureFrequency();
    return static_cast<int64_t>(static_cast<double>(gFrequency) * static_cast<double>(seconds));
}

// 0xb81520: frequency * milliseconds * 0.001f, truncated.
int64_t MillisecondsToTicks(float milliseconds) {
    EnsureFrequency();
    double v = static_cast<double>(gFrequency) * static_cast<double>(milliseconds);
    return static_cast<int64_t>(v * static_cast<double>(0.001f));
}

// 0xb81560
int64_t MicrosecondsToTicks(int64_t microseconds) {
    EnsureFrequency();
    int64_t q = microseconds / 1000000, r = microseconds % 1000000;
    return r * gFrequency / 1000000 + q * gFrequency;
}

int64_t Timer::ElapsedMicroseconds() const {
    return TicksToMicroseconds(ElapsedTicks());
}

double Timer::ElapsedSeconds() const {
    const auto ticks=ElapsedTicks();
    EnsureFrequency();
    return static_cast<double>(ticks) * static_cast<double>(gSecondsPerTick);
}

// 0xb81630
int64_t TicksSinceLastCall() {
    static int64_t previous = 0;                 // 0x18cef88
    int64_t now = GetTicks();
    int64_t delta = now - previous;
    previous = now;
    return delta;
}

// 0xb81660
const int64_t* GetStartTicks() {
    static int64_t start = GetTicks();           // 0x18f9c48, guard bit 0x18f9c50
    return &start;
}

} } // namespace gpg::time
