#pragma once
#include "LuaBindings.h"

namespace Moho {

// Resolve a virtual script and its registered hooks, evaluate in the
// optional environment, and restore the caller's Lua stack.
bool DoScript(lua_State*, const char* path, const LuaReference* environment = nullptr); // 0x503090
extern const LuaBinding DoScriptBindings[2];
void RegisterDoScript(lua_State*);

} // namespace Moho
