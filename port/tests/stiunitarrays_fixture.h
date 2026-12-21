#pragma once
#include "stiunitinfo_fixture.h"

namespace unitarrays {
using anires::U;
using anires::Check;
inline U Count(U i) {
    constexpr U n[]{1,4,5,2,0,8,1,0,6,2,4,3};
    return n[i%12];
}
inline U Ordinal(U i,U k) { return i*13+k; }
} // namespace unitarrays
