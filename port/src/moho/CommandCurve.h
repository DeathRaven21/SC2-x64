#pragma once
#include "gpg/Geometry.h"
#include <cstdint>

namespace Moho {
class PrimitiveBatch;

// Positions and tangents for the cubic Hermite curve between two waypoints.
struct CommandCurve {
    gpg::Vector3 from,to,depart,arrive;
    gpg::Vector3 Derivative(const gpg::Matrix4& basis,float t) const;           // 0xa2f640
    void Draw(PrimitiveBatch&,int segments,float width,std::uint32_t color,
              float startU,float repeat) const;                                  // 0xa277a0
};
} // namespace Moho
