#pragma once
#include "gpg/Geometry.h"

namespace Moho {
class Sim;
namespace draw { struct Camera; }

float EffectLOD(const draw::Camera&,gpg::Vector3);

// Each emitter shares one five-tick fog-of-war sample across the render cameras.
// A rejection by distance or frustum forces the next accepted camera to sample.
struct EffectVisibility {
    unsigned firstTick=0;
    bool visible=false;
    bool Rejected() { firstTick=0;return false; }
    bool InSight(const Sim&,gpg::Vector3 start,const gpg::Vector3* end=nullptr);
};
} // namespace Moho
