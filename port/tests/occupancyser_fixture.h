#pragma once
#include "aniresource_fixture.h"

namespace occupancyser {
using anires::Check;
using anires::U;
inline unsigned Pick(unsigned i,unsigned j) { return (i+j*7+(i>>3))%3; }
} // namespace occupancyser
