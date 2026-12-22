#pragma once

struct lua_State;
namespace Moho {
// HashString and GetBuildVersion are core globals. The remaining functions
// are exposed only in user states.
void MAUI_RegisterInputCoreMethods(lua_State*);
void MAUI_RegisterInputMethods(lua_State*);
} // namespace Moho
