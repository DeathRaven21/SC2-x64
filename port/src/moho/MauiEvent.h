#pragma once
#include "ScriptObject.h"
#include "ScopedWeakPtr.h"
#include <cstdint>

namespace Moho {
enum EMauiEventType : int {
    MET_MouseMotion=1,
    MET_MouseEnter=2,
    MET_MouseHover=3,
    MET_MouseExit=4,
    MET_ButtonPress=5,
    MET_ButtonDClick=6,
    MET_ButtonRelease=7,
    MET_WheelRotation=8,
    MET_KeyDown=10,
    MET_KeyUp=9,
    MET_Char=11,
    MET_JoystickAnalogMotion=12,
    MET_JoystickButtonPress=13,
    MET_JoystickButtonDClick=14,
    MET_JoystickButtonHeld=15,
    MET_JoystickButtonRelease=16,
    MET_JoystickConnected=17,
    MET_JoystickDisconnected=18,
    MET_JoystickIdleBeat=19,
    MET_JoystickWakeIdle=20
};
enum EMauiJoystickAxis : int {
    EMJA_None=0,
    EMJA_LeftThumbstick=1,
    EMJA_RightThumbstick=2,
    EMJA_LeftTrigger=3,
    EMJA_RightTrigger=4
};
enum EMauiJoystickButton : int {
    EMJB_None=14,
    EMJB_Start=0,
    EMJB_Back=1,
    EMJB_A=2,
    EMJB_B=3,
    EMJB_X=4,
    EMJB_Y=5,
    EMJB_LeftShoulder=6,
    EMJB_RightShoulder=7,
    EMJB_DPadUp=8,
    EMJB_DPadDown=9,
    EMJB_DPadLeft=10,
    EMJB_DPadRight=11,
    EMJB_LeftThumb=12,
    EMJB_RightThumb=13
};

void MAUI_RegisterEventTypes();

// The host supplies screen coordinates and button state. Each callback
// receives a separate table in the control's Lua VM.
struct MauiEvent {
    EMauiEventType type=MET_MouseMotion;
    float idleTime=0,x=0,y=0;
    int wheelRotation=0,wheelDelta=0;
    int keyCode=0,rawKeyCode=0;
    unsigned modifiers=0;
    ScopedWeakPtr<CScriptObject> control;
    EMauiJoystickAxis axis=EMJA_None;
    std::int16_t joystickX=0,joystickY=0;
    std::uint8_t trigger=0;
    EMauiJoystickButton button=EMJB_None;
    std::int16_t sampleX=0,sampleY=0;                                         // +0x30,+0x32 threshold sample

    LuaObject ToLua(lua_State*) const;                                        // 0x997290
};
bool HandleMauiEvent(CScriptObject&,const MauiEvent&,bool repeater=false);     // 0x9842e0
} // namespace Moho
