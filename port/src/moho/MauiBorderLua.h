#pragma once
struct lua_State;
namespace Moho {
class BatchTextureCache;
void MAUI_RegisterBorderMethods(lua_State*,BatchTextureCache* cache=nullptr);
}
