#include "MauiFrameInput.h"
#include "MauiFrame.h"
#include "MauiDragger.h"
#include "Joystick.h"

namespace Moho {
namespace {
ScopedWeakPtr<CScriptObject> hovered;
MauiSceneTarget* sceneHover=nullptr;
bool captured=false;
} // namespace

MauiFrameInput::~MauiFrameInput() {
    hovered.Set(nullptr);
    captured=false;
    sceneHover=nullptr;
}
void MauiFrameInput::CapturePointer(bool value) {
    if (value==captured) return;
    if (capture) capture(value);
    captured=value;
}
CMauiControl* MauiFrameInput::HoveredControl() { return static_cast<CMauiControl*>(hovered.Get()); }
MauiSceneTarget* MauiFrameInput::HoveredScene() { return sceneHover; }
bool MauiFrameInput::HasCapture() { return captured; }

void MauiFrameInput::HandleJoystick(const JoystickEvent& input) {
    if (disabled) return;
    using Pad=gpg::ial::Controller;
    const auto& state=input.state;
    auto e=MAUI_MakePointerEvent();
    e.modifiers=(state.buttons[Pad::A]?0x400u:0u) |
                (state.buttons[Pad::RightShoulder]?0x80u:0u) |
                (state.buttons[Pad::LeftShoulder]?0x40u:0u) |
                (state.rightTrigger.value>50?0x200u:0u) |
                (state.leftTrigger.value>50?0x100u:0u);
    switch (input.type) {
    case Joystick::Press:
    case Joystick::Release:
    case Joystick::DoubleClick:
    case Joystick::Hold:
        e.type=input.type==Joystick::Press ? MET_JoystickButtonPress:
               input.type==Joystick::Release ? MET_JoystickButtonRelease:
               input.type==Joystick::DoubleClick ? MET_JoystickButtonDClick:MET_JoystickButtonHeld;
        e.keyCode=input.button;
        e.button=EMauiJoystickButton(input.button);
        if (input.type==Joystick::Release && e.button==EMJB_A) e.modifiers|=0x400;
        break;
    case Joystick::Stick:
        e.type=MET_JoystickAnalogMotion;
        if (input.stick==0 || input.stick==1) {
            const bool left=input.stick==0;
            e.axis=left ? EMJA_LeftThumbstick:EMJA_RightThumbstick;
            auto stick=left ? state.left:state.right;
            auto raw=left ? state.rawLeft:state.rawRight;
            e.joystickX=stick.x;e.joystickY=stick.y;
            e.sampleX=raw.x;e.sampleY=raw.y;
        }
        break;
    case Joystick::Trigger:
        e.type=MET_JoystickAnalogMotion;
        if (input.trigger==0) { e.axis=EMJA_LeftTrigger;e.trigger=state.leftTrigger.value; }
        if (input.trigger==1) { e.axis=EMJA_RightTrigger;e.trigger=state.rightTrigger.value; }
        break;
    case Joystick::Connect: e.type=MET_JoystickConnected;break;
    case Joystick::Disconnect: e.type=MET_JoystickDisconnected;break;
    case Joystick::Idle: e.type=MET_JoystickIdleBeat;e.idleTime=input.time;break;
    case Joystick::Resume: e.type=MET_JoystickWakeIdle;e.idleTime=input.time;break;
    default:return;
    }
    auto* focus=MAUI_JoystickFocus();
    auto* scene=joystickFocus;
    if (!focus && !scene) return;
    e.control.Set(focus);
    auto* drag=MAUI_GetDragger();
    if (drag && e.type==MET_JoystickButtonRelease && e.keyCode==MAUI_DragKey()) {
        drag->OnRelease(e);
        MAUI_SetDragger(nullptr,nullptr,&e);
        return;
    }
    if (scene && (!scene->handle || scene->handle(e) || scene->mode!=1)) return;
    if (auto* target=static_cast<CMauiControl*>(e.control.Get())) target->Dispatch(e);
}
} // namespace Moho
