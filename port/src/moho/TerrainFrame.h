#pragma once
#include "WldTerrainRes.h"
#include "Camera.h"

namespace Moho {
class ShaderPrograms;

namespace draw {
// The world renderer at 0xa01d30 updates these after the active camera is
// known and before drawing terrain. Fog distance is relative to the eye.
struct TerrainFrame {
    float time=0;
    float focusDistance=0;
    float fogWidth=6;
    float intelWeight=0;
    gpg::Vector3 center{};
    unsigned width=1,height=1;
    void Apply(ShaderPrograms&,const CWldTerrainRes&,const Camera&) const;
};
} // namespace draw
} // namespace Moho
