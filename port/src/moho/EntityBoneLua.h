#pragma once
#include "Entity.h"
#include "LuaBindings.h"

namespace Moho {
// Numeric strings use the skeleton's name lookup, including the "-2" sentinel.
// Each caller applies its own range and validity checks to numeric indices.
inline int LuaBoneIndex(const Entity& entity,LuaArgument arg) {                // 0x77fd00
    if (arg.IsNumber()) return arg.ToInteger();
    if (const char* name=arg.ToString()) return entity.FindBone(name);
    return -1;
}

inline gpg::Vector3 LuaBonePosition(const Entity& entity,LuaArgument arg) {    // 0x77fd80
    return VTransform::Load(entity.WorldPose(LuaBoneIndex(entity,arg))).position;
}
} // namespace Moho
