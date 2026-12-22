#pragma once
struct lua_State;
namespace Moho {
// The control owner must outlive uses of the registered edit methods.
void MAUI_RegisterEditMethods(lua_State*);
} // namespace Moho
