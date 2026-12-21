#pragma once
#include "STIStates.h"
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
} // namespace Moho
