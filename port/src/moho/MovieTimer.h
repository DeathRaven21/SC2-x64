#pragma once
#include "MovieSound.h"
#include <optional>

namespace Moho {

struct MovieCounter {
    virtual ~MovieCounter()=default;
    virtual std::uint64_t Frequency()=0;
    virtual std::uint64_t Now()=0;
    static MovieCounter& Get();
};

class MovieTimer {
public:
    explicit MovieTimer(MovieCounter& counter=MovieCounter::Get());
    void Start();
    void Stop();
    double Milliseconds();
    void Print();
    MovieTime Time();
private:
    MovieCounter& mCounter;
    std::uint64_t mFrequency,mStart,mStop=0;
    bool mRunning=false;
};

// The player timer accumulates stopped segments. A counter discontinuity
// starts another segment using the previous raw sample as the cutoff.
class MovieSystemTimer {
public:
    explicit MovieSystemTimer(MovieCounter& counter=MovieCounter::Get()) : mCounter(counter) {}
    void Start();
    void Stop();
    void Pause(unsigned mode);
    MovieTime Time();
    void Sync() {}                                      // 0xa706b0
private:
    MovieCounter& mCounter;
    std::optional<MovieTimer> mTimer;
    MovieTime mSample;
    std::uint64_t mAccumulated=0,mLast=0;
    unsigned mMode=0;
};

} // namespace Moho
