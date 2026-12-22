#pragma once
struct lua_State;

namespace Moho {
class BatchTextureCache;
void MAUI_RegisterWheelSelectorMethods(lua_State*,BatchTextureCache* cache=nullptr);
} // namespace Moho
