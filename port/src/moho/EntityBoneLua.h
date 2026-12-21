#pragma once
#include "Entity.h"
#include "LuaBindings.h"

namespace Moho {
// Numeric strings use the skeleton's name lookup, including the "-2" sentinel.
// Each caller applies its own range and validity checks to numeric indices.
inline int LuaBoneIndex(const Entity& entity,LuaArgument arg) {
    if (arg.IsNumber()) return arg.ToInteger();
    if (const char* name=arg.ToString()) return entity.FindBone(name);
    return -1;
}
} // namespace Moho