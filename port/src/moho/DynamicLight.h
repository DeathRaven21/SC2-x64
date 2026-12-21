#pragma once
#include "STIStates.h"
#include "../gpg/FloatMath.h"
#include <vector>
#include "gpg/Geometry.h"

namespace Moho {
// CreateAttachLight at 0x755940 can emit multiple physical lights for
// one handle. The entity cleanup queue uses the per-light ID at +4.
struct DynamicLight {
    unsigned handle=0,id=0;
    gpg::Vector3 position{},direction{};
    float radius=0;
    int index=0;
    float fadeInTime=0,duration=0,fadeOutTime=0;
    EntId entity{0xf0000000u};
    int bone=-1;
};
static_assert(sizeof(DynamicLight)==0x3c);

// 0x68c2f0. The original vector constructs every float through x87, while
// the integer IDs, texture index and bone are copied without conversion.
inline void AppendDynamicLight(std::vector<DynamicLight>& dst,const DynamicLight& light) {
    auto value=light;
    for (unsigned i=0;i<3;++i) {
        value.position[i]=gpg::LoadX87(light.position[i]);
        value.direction[i]=gpg::LoadX87(light.direction[i]);
    }
    value.radius=gpg::LoadX87(light.radius);
    value.fadeInTime=gpg::LoadX87(light.fadeInTime);
    value.duration=gpg::LoadX87(light.duration);
    value.fadeOutTime=gpg::LoadX87(light.fadeOutTime);
    dst.push_back(value);
}
} // namespace Moho
