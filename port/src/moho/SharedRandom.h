#pragma once
#include "RandomStream.h"
#include <cstdint>
#include <mutex>

namespace Moho {

// Round one operation in an x87 simulation range calculation.
double RoundRangeValue(long double);
double RandomRange(CMersenneTwister&,float low,float high);                   // 0x50f390

// The audio and UI generators share this process-wide stream. The
// simulator keeps separate explicitly seeded streams.
class SharedRandom {
    std::mutex mutex;
    CRandomStream stream;
public:
    SharedRandom(int64_t unixSeconds,uint32_t ticks);                         // 0x10630c0
    static SharedRandom& Get();
    unsigned Next();                                                          // 0x537600
    bool Bit() { return (Next()&1)!=0; }                                      // 0x537670
    unsigned Integer(unsigned high) { return Integer(0,high); }                // 0xa31570
    unsigned Integer(unsigned low,unsigned high) {                            // 0xac15d0
        std::lock_guard<std::mutex> lock(mutex);
        return stream.mTwister.Integer(low,high);
    }
    float Range(float low,float high);                                        // 0x50f3c0
};

} // namespace Moho
