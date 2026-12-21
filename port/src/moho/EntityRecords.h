#pragma once
#include "EntitySpatial.h"
#include "ScopedWeakPtr.h"

namespace Moho {

// Entity +0x1ec. The weak link and both bone indices precede the transform
// from the child's attachment bone to the parent's attachment bone.
struct SEntAttachInfo {
    ScopedWeakPtr<Entity> mParent;
    int mParentBone=-1,mBone=-1;
    VTransform mOffset{{1,0,0,0},{}};
};

using PositionHistory=EntityPoseHistory;
void ENTITY_RegisterRecords();
} // namespace Moho
