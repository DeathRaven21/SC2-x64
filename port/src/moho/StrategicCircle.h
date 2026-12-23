#pragma once
#include "BoxCircle.h"
#include <functional>
#include <vector>

namespace Moho {
// Smallest screen circle used to place a strategic clump. A permutation of
// the original pointers leaves both the point order and unit order intact.
draw::Circle2f StrategicCircle(const std::vector<draw::Point2>& points,
                               const std::function<unsigned()>& random={});   // 0xdad420
} // namespace Moho
