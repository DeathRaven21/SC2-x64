#include "SharedRandom.h"
#include "gpg/Platform.h"
#include <ctime>

namespace Moho {

double RandomRange(CMersenneTwister& random,float low,float high) {
    // The original x87 stack uses 53-bit precision for each operation.
    return (double(high)-double(low))*random.Next()*0x1p-32+double(low);
}

SharedRandom::SharedRandom(int64_t unixSeconds,uint32_t ticks)
    : stream((unixSeconds>0x7fffd27f ? ~0u : uint32_t(unixSeconds))^ticks) {}

SharedRandom& SharedRandom::Get() {
    static const auto seconds=std::time(nullptr);
    static SharedRandom shared(seconds,PLAT_GetTickCount());
    return shared;
}

unsigned SharedRandom::Next() {
    std::lock_guard<std::mutex> lock(mutex);
    return stream.mTwister.Next();
}

float SharedRandom::Range(float low,float high) {
    std::lock_guard<std::mutex> lock(mutex);
    return float(RandomRange(stream.mTwister,low,high));
}

} // namespace Moho
