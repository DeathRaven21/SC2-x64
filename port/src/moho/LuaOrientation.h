#pragma once
#include "LuaBindings.h"

namespace Moho {
extern const LuaBinding LuaOrientationBindings[4];
void RegisterLuaOrientation(lua_State*);
} // namespace Moho
