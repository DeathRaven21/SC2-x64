#pragma once
#include "WorldParticle.h"
#include <vector>

namespace Moho {
namespace draw {

Rotation Nlerp(const Rotation& a,const Rotation& b,float t);                    // 0x51d3a0
gpg::Vector3 TransformPoint(const Pose&,gpg::Vector3);                         // 0x4cd640

} // namespace draw

struct BeamVertex {
    gpg::Vector3 position,direction;
    float width;
    Vector4f color;
    float u,v;
    float parameters[2];
};
static_assert(sizeof(BeamVertex)==0x3c);

void AppendBeam(const SWorldBeam&,float time,std::vector<BeamVertex>&);         // 0x4be0b0

} // namespace Moho
