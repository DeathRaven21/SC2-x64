#pragma once
struct lua_State;

namespace Moho {
struct ID3DDeviceResources;
void MAUI_RegisterWheelBitsMethods(lua_State*,ID3DDeviceResources* resources=nullptr);
} // namespace Moho
