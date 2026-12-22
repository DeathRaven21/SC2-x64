#include "UISceneTicks.h"
#include "UISceneStack.h"
#include "GameTime.h"
#include "Joystick.h"
#include "../gpg/FloatMath.h"
#include <cstdlib>

namespace Moho::ui {
double SceneTicks::Seconds() const { return clock?clock():GameSeconds(); }

bool SceneTicks::Dispatch(Element& target,const MauiEvent& event) {
    const bool motion=event.type==MET_JoystickAnalogMotion;
    if (navigation && motion && event.axis!=EMJA_LeftTrigger && event.axis!=EMJA_RightTrigger &&
        !Ready()) return false;

    // The deadline is advanced even for blocked sticks. Propagation to a
    // parent goes through the time gate again, with that new deadline.
    if (std::abs(int(event.joystickX))>=0x1ea9 || std::abs(int(event.joystickY))>=0x1ea9)
        Delay();
    if (motion && ((event.axis==EMJA_LeftThumbstick && leftBlocked) ||
                   (event.axis==EMJA_RightThumbstick && rightBlocked))) return false;

    if (handle?handle(target,event):target.Dispatch(event,actions)) return true;
    auto* parent=static_cast<Element*>(target.parent);
    return parent && Dispatch(*parent,event);
}

void SceneTicks::SetFocus(Element* target) {
    if (focus && focus!=target) {
        MauiEvent event;
        event.type=MET_MouseExit;
        event.x=event.y=-1;
        Dispatch(*focus,event);
    }
    focus=target;
    if (focus) {
        MauiEvent event;
        event.type=MET_MouseEnter;
        event.x=event.y=-1;
        Dispatch(*focus,event);
    }
}

void SceneTicks::Repeat() {
    if (!navigation || !Ready()) return;
    Element* target=focus;
    if (!target) return;
    const auto& pad=Joystick::Get().LastLiveState();
    if (!pad.left.x && !pad.left.y) return;
    MauiEvent event;
    event.type=MET_JoystickAnalogMotion;
    event.x=event.y=-1;
    event.axis=EMJA_LeftThumbstick;
    event.joystickX=pad.left.x;
    event.joystickY=pad.left.y;
    event.sampleX=pad.rawLeft.x;
    event.sampleY=pad.rawLeft.y;
    Dispatch(*target,event);
}

void SceneTicks::Update(float elapsed,SceneStack* stack) {
    if (!enabled) return;
    if (stack) stack->Update(elapsed);
    callbacks.Notify(true,gpg::LoadX87(elapsed));
    if (rate!=analogRepeatRate) ResetRate();
    Repeat();
    const auto& pad=Joystick::Get().LastLiveState();
    if (!pad.left.x && !pad.left.y) leftBlocked=false;
    if (!pad.right.x && !pad.right.y) rightBlocked=false;
}
} // namespace Moho::ui