#pragma once
#include "RandomStream.h"
#include <mutex>

namespace Moho::effect_detail {
// The presentation effects share one stream. No draws enter simulation checksums.
struct RandomSource {
    std::mutex mutex;
    CMersenneTwister generator;
    static RandomSource& Get();                                              // 0x18cbcc8
};
} // namespace Moho::effect_detail
