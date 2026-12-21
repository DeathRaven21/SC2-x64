#pragma once
#include "LuaBindings.h"

namespace Moho {

// User registers print. Core registers LOG, WARN and SPEW.
extern const LuaBinding LuaPrintBinding;
extern const LuaBinding LuaLogBindings[3];
void RegisterLuaLog(lua_State*);
void RegisterLuaPrint(lua_State*);

} // namespace Moho
