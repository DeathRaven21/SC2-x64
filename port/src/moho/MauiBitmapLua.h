#pragma once
struct lua_State;

namespace Moho {
class BatchTextureCache;
class LuaMetatableFactory;
LuaMetatableFactory& MAUI_BitmapFactory();
// A supplied texture cache must outlive the state and all created controls.
void MAUI_RegisterBitmapMethods(lua_State*,BatchTextureCache* cache=nullptr);
} // namespace Moho
