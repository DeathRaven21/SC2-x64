#pragma once

struct lua_State;
namespace Moho {
struct WorldViewSession;
class LuaMetatableFactory;
LuaMetatableFactory& MAUI_WorldViewFactory();
// The session and its borrowed controls must outlive the registered Lua methods.
void MAUI_RegisterWorldViewMethods(lua_State*,WorldViewSession&);
} // namespace Moho
