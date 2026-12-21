#pragma once
#include "gpg/Geometry.h"
#include <vector>

namespace Moho {
// The utility owns the point arrays. Bases and defensive points keep the
// smaller index records keyed by the two engineer blueprint parameters.
struct SkirmishPositionIndex {
    int jumps=0,step=0;
    unsigned index=0;
};
struct SkirmishPositions {
    gpg::Vector3 center{};
    std::vector<gpg::Vector3> points;
    int jumps=0,step=0;
};
} // namespace Moho
