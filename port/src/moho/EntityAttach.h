#pragma once
#include "ScopedWeakPtr.h"
#include "TransformReflect.h"
#include <vector>

namespace Moho {
class Entity;
using AttachedEntities=std::vector<ScopedWeakPtr<Entity>>;
AttachedEntities& EntityChildren(Entity&);                                     // 0x67a530
bool AttachEntity(Entity& child,Entity& parent,int parentBone,int childBone,
                  const VTransform& offset);                                  // 0x75f050
bool DetachEntity(Entity& child,Entity& parent);                               // 0x75f1f0
} // namespace Moho
