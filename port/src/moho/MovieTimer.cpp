#include "MovieTimer.h"
#include "gpg/Platform.h"
#include <cstdio>

namespace Moho {
namespace {
struct SystemCounter final : MovieCounter {
    std::uint64_t Frequency() override {
        std::int64_t ticks;
        PLAT_QueryPerformanceFrequency(&ticks);
        return std::uint64_t(ticks);
    }
    std::uint64_t Now() override {
        // The original supplies zero for the affinity mask and restores the
        // returned zero mask. Neither call changes the caller's affinity.
        std::int64_t value;
        PLAT_QueryPerformanceCounter(&value);
        return std::uint64_t(value);
    }
};
} // namespace

MovieCounter& MovieCounter::Get() {
    static SystemCounter source;
    return source;
}

MovieTimer::MovieTimer(MovieCounter& counter) // 0xa714a0
    : mCounter(counter),mFrequency(counter.Frequency()),mStart(counter.Now()) {
    Start();
}

void MovieTimer::Start() { // 0xa71560
    mStart=mCounter.Now();
    mRunning=true;
}

void MovieTimer::Stop() { // 0xa715a0
    mStop=mCounter.Now();
    mRunning=false;
}

MovieTime MovieTimer::Time() { // 0xa71690
    return {(mRunning?mCounter.Now():mStop)-mStart,mFrequency};
}

double MovieTimer::Milliseconds() { // 0xa715e0
    auto time=Time();
    return double(static_cast<long double>(std::int64_t(time.count))*1000.0L/std::int64_t(time.frequency));
}

void MovieTimer::Print() { // 0xa71670
    std::printf("Elapse Time = %f\n",Milliseconds());
}

void MovieSystemTimer::Start() { // 0xa706c0
    if (!mTimer) mTimer.emplace(mCounter);
    mAccumulated=0;
    mTimer->Start();
}

void MovieSystemTimer::Stop() { // 0xa706f0
    if (!mTimer) return;
    mTimer->Stop();
    mAccumulated=0;
    mTimer.reset();
}

void MovieSystemTimer::Pause(unsigned mode) { // 0xa70730
    if (!mTimer || mMode==mode) return;
    if (mode==1) {
        mTimer->Stop();
        mSample=mTimer->Time();
        mAccumulated+=mSample.count;
    } else {
        mTimer->Start();
    }
    mMode=mode;
}

MovieTime MovieSystemTimer::Time() { // 0xa70790
    if (!mTimer) return {};
    if (mMode==1) return {mAccumulated,mSample.frequency};
    mSample=mTimer->Time();
    auto elapsed=static_cast<long double>(mSample.count-mLast);
    if (elapsed/mSample.frequency>0.5L) {
        mAccumulated+=mLast;
        mTimer->Stop();
        mTimer->Start();
        mSample=mTimer->Time();
    }
    mLast=mSample.count;
    return {mAccumulated+mLast,mSample.frequency};
}

} // namespace Moho
