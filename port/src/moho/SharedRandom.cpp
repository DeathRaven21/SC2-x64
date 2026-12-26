#include "SharedRandom.h"
#include "SimPrecision.h"
#include "gpg/Platform.h"
#include <ctime>
#include <cmath>

namespace Moho {

double RoundRangeValue(long double value) {
    // _PC_24 changes the significand width but keeps the x87 exponent.
    // A float store can overflow before the following 2^-32 scale, or
    // underflow a small spread before the next addition.
    const float narrow=float(value);
    if (std::isnormal(narrow) || value==0 || !std::isfinite(value)) return narrow;
    int exponent;
    const float mantissa=float(std::frexp(value,&exponent));
    return std::ldexp(double(mantissa),exponent);
}

double RandomRange(CMersenneTwister& random,float low,float high) {
    const unsigned value=random.Next();
    if (SimPrecision::Single()) {
        // 0x50f399 uses a signed FILD. Only the negative half receives
        // the extra addition of 2^32, which rounds before the multiply.
        const long double draw=value>0x7fffffffu ? static_cast<long double>(float(value)) : value;
        const auto width=RoundRangeValue(static_cast<long double>(high)-low);
        const auto product=RoundRangeValue(width*draw);
        return RoundRangeValue(product*0x1p-32L+low);
    }
    return (double(high)-double(low))*value*0x1p-32+double(low);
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
