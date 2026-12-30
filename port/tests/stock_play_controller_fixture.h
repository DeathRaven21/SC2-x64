#pragma once
#include "gpg/Input.h"
#include <cstdint>

namespace stockplay {
// An isolated processed sample for deterministic hidden-window checks. The
// production joystick detects changes from the raw fields, so mirror both
// pairs when advancing the sample. Never ask XInput for a device.
struct ControllerFixture final : gpg::ial::Device {
    using State=gpg::ial::Controller::CONTROLLER_STATE;
    State state{};
    std::uint64_t clock=0;
    unsigned polls=0;
    ControllerFixture() {
        state.connected=true;
        context.AddController(new Pad(state));
    }
    std::uint64_t Step(unsigned milliseconds=8) { return clock+=milliseconds; }
    gpg::ial::DeviceContext& GetContext() override { return context; }
    std::uint32_t Status() const override { return 0; }
    std::uint32_t Poll() override { ++polls;return context.GetController(0).Poll(); }
    void Refresh() override { Poll();Poll(); }
private:
    struct Pad final : gpg::ial::Controller {
        const State& sample;
        explicit Pad(const State& s):sample(s) {}
        bool Poll() override {
            CopyCurrentStateToPreviousState();
            current_.connected=sample.connected;
            if (!current_.connected) return false;
            current_=sample;
            current_.rawLeft=current_.left;
            current_.rawRight=current_.right;
            current_.rawLeftTrigger=current_.leftTrigger;
            current_.rawRightTrigger=current_.rightTrigger;
            return WasAnyButtonPressed() || WasAnyButtonReleased() ||
                   LeftThumbstickChanged() || RightThumbstickChanged() ||
                   LeftTriggerChanged() || RightTriggerChanged();
        }
        void UpdateVibration() override { current_.vibrationPending=false; }
    };
    gpg::ial::DeviceContext context;
};

// The device is injected only in the hidden test, before the first update.
template<class Player>
void CheckController(Player& p) {
    using namespace Moho;
    using Pad=gpg::ial::Controller;
    using stockskirmish::Require;
    auto& s=p.s;
    auto& pad=p.controller;
    auto& hud=p.panels.hud;
    Require(!IsWindowVisible(p.host.window) && p.padFixture && !pad.Active(),"Hidden pad host");
    auto& device=*p.padFixture;
    auto& state=device.state;
    s.orders.Select({},true);
    s.input.mouse.inside=false;
    auto frame=[&] { p.Update(.008); };
    auto press=[&](unsigned button,bool value) { state.buttons[button]=value;frame(); };
    auto trigger=[&](unsigned pressure) { state.leftTrigger.value=pressure;frame(); };
    frame();
    frame();
    Require(device.polls==1 && !pad.Active() && !pad.Layout(),"Connected neutral pad");
    auto* mapping=pad.Mapper();
    Require(mapping!=nullptr,"Player joystick has a button map");
    for (int i=0;i<18;++i)
        Require(mapping->Lookup(i)==i && mapping->Reverse(i)==i && mapping->Index(mapping->Name(i))==i,
                "Stock button, stick and trigger mapping");
    std::puts("Controller loaded all 18 PC button, stick and trigger mappings");
    trigger(50);
    Require(!pad.Active(),"Trigger threshold");
    trigger(0);
    press(Pad::A,true);
    auto& point=s.cursorState.current;
    Require(pad.Active() && point.feedback.x==width/2 && point.feedback.y==height/2 &&
            point.target.Get()==s.receiver.FindUnit({0}),"Centered commander target");
    press(Pad::A,false);
    Require(s.driver.mSelection.Contains(0) && !s.input.SelectionDrag(),"Controller selected commander");
    p.CapturePanel(".center.png");
    trigger(51);
    Require(pad.Focused() && pad.Layout() && pad.Layout()->panel.scene,"Controller ability focus");
    auto* scene=pad.Layout()->panel.scene;
    auto* icon=scene->Find("l_up_icon");
    auto* flash=scene->Find("l_up_flash");
    auto* label=scene->Find("label_abil_name");
    Require(scene->visible && scene->Find("l_abils") && icon && flash && label,"Controller scene");
    p.CapturePanel(".commands.png");
    press(Pad::Up,true);
    Require(label->visible && label->style.text=="Guard/Assist" && icon->buttonState==2 &&
            flash->visible,"Controller Guard/Assist");
    p.CapturePanel(".guard.png");
    press(Pad::Up,false);
    Require(icon->buttonState==0 && !flash->visible && GetUserCommandMode(s.L).name=="order",
            "Controller Guard order");
    trigger(1);
    Require(pad.Focused() && scene->visible,"Hold command layer at low pressure");
    trigger(0);
    Require(!pad.Focused() && !scene->visible,"Release controller command layer");
    press(Pad::B,true);
    press(Pad::B,false);
    Require(GetUserCommandMode(s.L).name.empty(),"Cancel controller guard");
    std::puts("Controller center, Guard/Assist and cancel passed");

    // The right trigger forces the world command graph independently
    // of the keyboard Shift state. The left trigger owns the ability UI.
    auto orders=[&](unsigned pressure) { state.rightTrigger.value=pressure;frame(); };
    p.v.Focus(s.initialFocus.x+14,s.initialFocus.z-10,55);
    frame();
    press(Pad::X,true);
    press(Pad::X,false);
    auto* unit=s.receiver.FindUnit({0});
    auto* move=unit && unit->mQueue?unit->mQueue->First():nullptr;
    Require(move && (move->Type()==UNITCOMMAND_Move || move->Type()==UNITCOMMAND_FormMove),
            "Controller movement");
    orders(50);
    p.CapturePanel(".threshold.png");
    Require(!s.input.ActiveGraph() && !p.controls.keys[VK_SHIFT],"Controller order threshold");
    orders(51);
    p.CapturePanel(".waypoint.png");
    auto queued=[&] {
        auto graph=s.input.ActiveGraph();
        auto* cmd=unit->mQueue->First();
        return cmd && graph && graph->Visible() && graph->Find(*cmd) && graph->Lines().size();
    };
    Require(queued(),"Controller move waypoint");
    trigger(90);
    p.Render(true);
    Require(pad.Focused() && !s.input.ActiveGraph(),"Ability layer hides orders");
    trigger(0);
    p.Render(true);
    Require(!pad.Focused() && queued(),"Controller command graph returns");
    orders(50);
    p.Render(true);
    Require(!s.input.ActiveGraph(),"Release controller orders");
    orders(0);
    p.controls.Stop();
    p.v.Focus(s.initialFocus.x,s.initialFocus.z,55);
    frame();
    std::puts("Controller right trigger waypoint and ability focus passed");

    // Exercise the same paused warning owner used by an authored ability.
    auto ok=pad.localize(nullptr,"dialog_ok"),cancel=pad.localize(nullptr,"dialog_cancel");
    Require(!ok.empty() && !cancel.empty() && ok!="dialog_ok" && cancel!="dialog_cancel",
            "Localized warning buttons");
    int answer=-1;
    DialogRequest request;
    request.text="Confirm controller action?";
    request.labels={ok.c_str(),cancel.c_str(),nullptr};
    request.callbacks[0]=[&] { answer=0; };
    request.callbacks[1]=[&] { answer=1; };
    request.pause=true;
    press(Pad::A,true);
    pad.dialog(request);
    auto tick=s.sim.mTick;
    press(Pad::A,false);
    for (int i=0;i<14;++i) frame();
    Require(answer==-1 && p.panels.Warning() && s.sim.mTick==tick,"Do not accept on opening release");
    p.CapturePanel(".warning.png");
    // Lose the pad before the confirmation button can be released.
    // Reconnecting with it held must not answer the pending question.
    press(Pad::A,true);
    state.connected=false;
    frame();
    Require(answer==-1 && p.panels.Warning() && !pad.Active() && !s.services.controller &&
            s.sim.mTick==tick,"Preserve the warning on disconnect");
    state.connected=true;
    frame();
    press(Pad::A,false);
    frame();
    Require(answer==-1 && p.panels.Warning() && s.sim.mTick==tick,
            "Reconnected release cannot confirm");
    std::puts("Controller warning stayed open across disconnect and held reconnect");
    press(Pad::B,true);
    press(Pad::B,false);
    Require(answer==1 && !hud.ConfirmingExit() && !pad.Active(),"Controller warning cancelled");
    pad.dialog(request);
    p.PanelClick("b_1_2");
    Require(answer==0 && !p.panels.Modal(),"PC warning confirmation");
    frame();
    state.left.x=19000;
    frame();
    Require(pad.Active() && s.input.stick.leftX==19000,"Controller camera");
    p.host.Post(WM_MOUSEMOVE,0,MAKELPARAM(490,310));
    p.controls.Poll();
    Require(!pad.Active() && !s.services.controller && !s.input.stick.leftX &&
            p.controls.x==490 && p.controls.y==310,"Return to PC");
    frame();
    Require(!pad.Active(),"Ignore held stick after mouse");
    state.left.x=0;
    frame();
    state.left.x=16000;
    frame();
    Require(pad.Active(),"Fresh stick input");
    state.connected=false;
    frame();
    Require(!pad.Active() && !s.services.controller && !s.input.stick.leftX,"Controller disconnect");
    p.PanelClick("btn_acu");
    frame();
    Require(s.driver.mSelection.Contains(0) && !p.panels.Modal(),"Mouse selection after disconnect");
    p.CapturePanel(".pc.png");
    std::printf("Controller warning, mouse, reconnect latch and disconnect passed %u polls\n",device.polls);
}
} // namespace stockplay
