#include "MauiJoystickLua.h"
#include "MauiEvent.h"
#include "Joystick.h"
#include "LuaDiagnostic.h"
#include "LuaBinder.h"
extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

namespace Moho {
namespace {
template<class Enum,bool (Joystick::*query)(int)>
int Read(lua_State* L) {
    Enum code{};
    LuaSetEnum(L,gpg::REF_Make(&code),luaL_checkstring(L,1));
    auto* joystick=static_cast<Joystick*>(LuaBindingContext(L));
    lua_pushboolean(L,(joystick->*query)(code));
    return 1;
}
} // namespace

void MAUI_RegisterJoystickMethods(lua_State* L,Joystick* device) {
    MAUI_RegisterEventTypes();
    if (!device) device=&Joystick::Get();
    LuaInitGroups groups;
    CScrLuaBinder down(groups.user,{"IsJoystickButtonDown","IsJoystickButtonDown(buttonCode)",
        Read<EMauiJoystickButton,&Joystick::ButtonDown>},"<global>",nullptr,device);
    // The two button globals both dispatch to 0x9a4640, including the one
    // named Released. The trigger aliases do use different thresholds.
    CScrLuaBinder released(groups.user,{"IsJoystickButtonReleased","IsJoystickButtonReleased(buttonCode)",
        Read<EMauiJoystickButton,&Joystick::ButtonDown>},"<global>",nullptr,device);
    CScrLuaBinder trigger(groups.user,{"IsJoystickTriggerDown","bool = IsJoystickTriggerDown(buttonCode)",
        Read<EMauiJoystickAxis,&Joystick::TriggerDown>},"<global>",nullptr,device);
    CScrLuaBinder up(groups.user,{"IsJoystickTriggerReleased","bool = IsJoystickTriggerReleased(buttonCode)",
        Read<EMauiJoystickAxis,&Joystick::TriggerUp>},"<global>",nullptr,device);
    groups.user.Apply(L);
}
} // namespace Moho
