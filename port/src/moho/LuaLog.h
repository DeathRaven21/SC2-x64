#pragma once
#include "LuaBindings.h"

namespace Moho {

// User registers print. Core registers LOG, WARN and SPEW.
extern const LuaBinding LuaPrintBinding;
extern const LuaBinding LuaLogBindings[3];
void RegisterLuaLog(lua_State*);
void RegisterLuaPrint(lua_State*);
int LuaPrintLines(lua_State*,void (*output)(lua_State*,const char*));            // 0x501950

} // namespace Moho
