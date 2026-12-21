#pragma once
#include "LuaBindings.h"
#include <string>

namespace Moho {

extern const LuaBinding LocalizationBindings[2];
void LOC_RegisterLua(lua_State*);
std::string LOC(lua_State*,const char* text);                                 // 0x4a1800

} // namespace Moho
