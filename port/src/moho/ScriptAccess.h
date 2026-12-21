#pragma once
#include "LuaObject.h"

namespace Moho {

const char* ScriptTypeName(const gpg::RRef&);                                 // 0x50e0a0
unsigned ScriptFieldCount(const gpg::RRef&);                                  // 0x50e0d0
bool LuaStringCompatible(const LuaObject&);                                   // 0x50e2f0
bool LuaStringCompatible(lua_State*,int index);                              // 0x50e310
// Consume the environment at the top even if the target is absent.
void LuaSetEnvironment(lua_State*,int index);                                 // 0x50e210

} // namespace Moho
