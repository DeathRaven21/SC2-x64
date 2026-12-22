#include "mauiframe_native.h"
#include "framejoy_fixture.h"
#include "../src/moho/MauiDragger.h"

namespace mauitest {
struct Drag : IMauiDragger {
    void OnRelease(const MauiEvent& e) override { std::printf("release %u ",U(e.keyCode)); }
    void OnCancel() override { std::printf("cancel "); }
};
struct Native : FrameRoot {
    void Submit(Route route,JoySample& sample) {
        auto* label=frame->Next(frame.get());
        Check(label);
        MAUI_SetJoystickFocus(route.Focus()?label:nullptr);
        MauiSceneTarget scene{[&](const MauiEvent& e) {
            auto pack=[](std::int16_t x,std::int16_t y) {
                return U(std::uint16_t(x))|(U(std::uint16_t(y))<<16);
            };
            if (e.type!=MET_JoystickIdleBeat && e.type!=MET_JoystickWakeIdle) Check(e.idleTime==0);
            if (e.axis!=EMJA_LeftThumbstick && e.axis!=EMJA_RightThumbstick) Check(!e.sampleX && !e.sampleY);
            Trace(e.type,e.keyCode,Bits(e.x),Bits(e.y),e.modifiers,e.button,e.axis,e.trigger,
                  pack(e.joystickX,e.joystickY),pack(e.sampleX,e.sampleY),Bits(e.idleTime),e.control.Get()!=nullptr);
            return route.Consume();
        },route.Mode()};
        auto& input=frame->Input();
        input.joystickFocus=route.Scene()?&scene:nullptr;
        input.disabled=route.Disabled();
        Drag drag;
        if (route.Drag()) {
            MauiEvent event;
            event.keyCode=sample.button;
            MAUI_SetDragger(nullptr,&drag,&event);
        }
        JoystickEvent e(*sample.live);
        e.type=sample.type;
        e.button=sample.button;
        e.stick=sample.stick;
        e.trigger=sample.trigger;
        e.state=sample.state;
        e.time=sample.time;
        input.HandleJoystick(e);
        if (route.Drag()) MAUI_SetDragger(nullptr,nullptr,nullptr);
        MAUI_SetJoystickFocus(nullptr);
        input.joystickFocus=nullptr;
        input.disabled=false;
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::JoyCases<mauitest::Native>(argc,argv); }
