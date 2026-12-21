#pragma once
#include "LuaObject.h"
#include <cstdint>
#include <string>

namespace Moho {

// Named colors or six/eight hexadecimal digits, packed as AARRGGBB.
bool SCR_ParseColor(const char* text,uint32_t& color);                        // 0x4e7160
uint32_t SCR_Color(const LuaObject& value);                                   // 0x4e72f0
uint32_t SCR_Color(const std::string& text);                                  // 0x4e7330
LuaObject SCR_ColorObject(lua_State*,uint32_t value);                         // 0x4e7370

extern const LuaBinding ScriptColorBindings[1];
void RegisterScriptColorBindings(lua_State*);

} // namespace Moho
