#pragma once
#include "gpg/Time.h"
#include <ctime>
#include <string>

namespace Moho {

// One origin for the audio timestamps, profiler and game clocks (0x18f9c48).
inline const gpg::time::Timer& GameTimer() {
    static const gpg::time::Timer start{gpg::time::GetTicks()};
    return start;
}
inline int64_t GameTicks() { return GameTimer().ElapsedTicks(); }             // 0x519d60
inline double GameSeconds() { return GameTimer().ElapsedSeconds(); }          // 0x51b820

struct LocalDate {
    uint16_t year;
    uint8_t month,day,hour,minute,second,weekday;
    uint16_t yearday;
};

struct GameDateTime {
    int64_t timestamp;
    uint64_t seconds;
    uint32_t milliseconds;
    struct Source {
        int64_t (*now)();
        void (*sample)(uint64_t&,uint32_t&);
    };
    static GameDateTime Capture(const Source* source=nullptr);                // 0x51b6b0
    bool Local(LocalDate& out) const;                                         // 0x51b6f0
    bool UTC(std::tm& out) const;                                             // 0x519da0
    double Since(const GameDateTime& earlier) const;                           // 0x51b790
};

std::string LogTimestamp(std::time_t now);                                    // 0x51b750

} // namespace Moho
