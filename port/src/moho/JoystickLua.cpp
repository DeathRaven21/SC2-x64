#include "Joystick.h"
#include "LuaBinder.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
Joystick& Target(lua_State* L) {
    return *static_cast<Joystick*>(LuaBindingContext(L));
}

int Create(lua_State* L) {                                                     // 0x9a4790
    float left=float(lua_tonumber(L,1));
    float right=float(lua_tonumber(L,2));
    float duration=float(lua_tonumber(L,3));
    Target(L).CreateVibrationEffect(left,right,duration);
    return 0;
}
int Disable(lua_State* L) { Target(L).DisableVibrations();return 0; }           // 0x9a48a0
int Enable(lua_State* L) { Target(L).EnableVibrations();return 0; }             // 0x9a4960
int Kill(lua_State* L) { Target(L).KillVibrations();return 0; }                 // 0x9a4a00
int Capture(lua_State* L) { Target(L).CapturePrimary();return 0; }             // 0x9a4ac0
int DropCapture(lua_State* L) { Target(L).ReleasePrimary();return 0; }             // 0x9a4b60
} // namespace

void Joystick::Bind(lua_State* L) {
    static LuaMetatableFactory factory;
    LuaInitGroups groups;
    CScrLuaBinder create(groups.user,{"CreateVibrationEffect",
        "CreateVibrationEffect( leftMotorSpeedRatio, rightMotorSpeedRatio, duration )",Create},
        "Joystick",&factory,this);
    CScrLuaBinder disable(groups.user,{"DisableVibrations",
        "DisableVibrations - stop existing vibration and disallow any in the future",Disable},
        "<global>",nullptr,this);
    CScrLuaBinder enable(groups.user,{"EnableVibrations",
        "EnableVibrations - enable the vibrations of the joystick",Enable},"<global>",nullptr,this);
    CScrLuaBinder kill(groups.user,{"KillVibrations",
        "KillVibrations - kill any current vibrations of the joystick",Kill},"<global>",nullptr,this);
    CScrLuaBinder capture(groups.user,{"SetPrimaryJoystick",
        "SetPrimaryJoystick - makes the joystick that pressed/released a button the primary joystick (per TCR)",
        Capture},"<global>",nullptr,this);
    CScrLuaBinder release(groups.user,{"ReleasePrimaryJoystick",
        "ReleasePrimaryJoystick - release the primary joystick and scans all connected joysticks",DropCapture},
        "<global>",nullptr,this);
    groups.user.Apply(L);
}
} // namespace Moho
