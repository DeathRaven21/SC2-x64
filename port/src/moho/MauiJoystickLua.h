#pragma once
struct lua_State;
namespace Moho {
class Joystick;
void MAUI_RegisterJoystickMethods(lua_State*,Joystick* device=nullptr);
} // namespace Moho
