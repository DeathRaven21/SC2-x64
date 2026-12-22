#include "Joystick.h"
#include "gpg/Log.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace Moho {
namespace {
using Pad=gpg::ial::Controller;
using State=Pad::CONTROLLER_STATE;

State& Live(Pad& pad) {
    // Controller exposes a const view. Event assignment in SC2 updates that
    // same sample in place. The originating controller is always mutable.
    return const_cast<State&>(pad.GetControllerState());
}

int Milliseconds(float value) {
    return value>=-0x1p31f && value<0x1p31f?int(value):std::numeric_limits<int>::min();
}

std::uint16_t Motor(float ratio) {
    if (!(ratio<1)) ratio=1;
    if (ratio<0) ratio=0;
    return std::uint16_t(ratio*65535.0f);
}
} // namespace

void ControllerAll::Merge(State& dst,const State& src) {
    for (int k=0;k<ButtonCount;++k) dst.buttons[k]|=src.buttons[k];
    dst.connected|=src.connected;
    dst.vibrationPending|=src.vibrationPending;
    dst.left=src.left;
    dst.right=src.right;
    dst.leftTrigger=src.leftTrigger;
    dst.rightTrigger=src.rightTrigger;
    dst.rawLeft=src.rawLeft;
    dst.rawRight=src.rawRight;
    dst.rawLeftTrigger=src.rawLeftTrigger;
    dst.rawRightTrigger=src.rawRightTrigger;
    dst.leftMotor=src.leftMotor;
    dst.rightMotor=src.rightMotor;
}

void ControllerAll::Include(const Controller& source) {
    Merge(current_,source.GetControllerState());
    Merge(previous_,source.GetPreviousControllerState());
}

Pad* ControllerAll::Selected() const {
    auto* d=Device();
    if (slot<0 || !d) return nullptr;
    auto& context=d->GetContext();
    return unsigned(slot)<context.GetControllerCount()?&context.GetController(slot):nullptr;
}
bool ControllerAll::Poll() {
    auto* selected=Selected();
    return selected && selected->Poll();
}
void ControllerAll::UpdateVibration() {
    if (auto* selected=Selected()) selected->UpdateVibration();
}

Joystick& Joystick::Get() {
    static Joystick singleton;
    return singleton;
}
Joystick::Joystick(gpg::ial::Device* device) { all.UseDevice(device); }

void Joystick::SetTimers(StartTimer callback) {
    startTimer=std::move(callback);
    useJoystickInput=bool(startTimer);
    if (startTimer) startTimer(PollTimer,8,false);
}

Pad* Joystick::GetController() {
    all.Reset();
    if (all.Slot()!=-1) return all.Selected();
    if (auto* device=all.Device()) {
        auto& context=device->GetContext();
        for (unsigned i=0;i<context.GetControllerCount();++i) {
            auto& c=context.GetController(i);
            all.Include(c);
            if (c.IsConnected()) {
                // 0x9a361a writes zero even if an earlier slot was unplugged.
                primary=0;
                break;
            }
        }
    }
    return &all;
}

void Joystick::CapturePrimary() {
    {
        std::lock_guard guard(lock);
        GetController();
        captured=primary!=-1;
        if (captured) all.Select(primary);
    }
    if (captured) gpg::LOG_Printf("\nCAPTURING FROM JOYSTICK: %d\n\n",primary);
}
void Joystick::SetPrimary(int slot) {
    captured=true;
    all.Select(primary=slot);
    FlushInput();
    all.Reset();
}
void Joystick::ReleasePrimary() {
    std::lock_guard guard(lock);
    captured=false;
    all.Select(primary=-1);
}

bool Joystick::ButtonDown(int button) {
    if (mapper) button=mapper->UnmapButton(button);
    auto* selected=GetController();
    // EMJB_None is 14. The original reads the next packed byte, which
    // is the low byte of the filtered left stick X coordinate.
    if (selected && button==Pad::ButtonCount)
        return (selected->LeftThumbstick().x&255)!=0;
    return selected && unsigned(button)<Pad::ButtonCount &&
           selected->IsButtonDown(Pad::CONTROLLER_BUTTON(button));
}
bool Joystick::ButtonReleased(int button) {
    if (mapper) button=mapper->UnmapButton(button);
    auto* selected=GetController();
    if (selected && button==Pad::ButtonCount)
        return !(selected->LeftThumbstick().x&255) &&
               (selected->GetPreviousControllerState().left.x&255)!=0;
    return selected && unsigned(button)<Pad::ButtonCount &&
           selected->IsButtonReleased(Pad::CONTROLLER_BUTTON(button));
}
bool Joystick::TriggerDown(int key) {
    auto* c=GetController();
    return c && ((key==3 && c->LeftTrigger().value>200) ||
                 (key==4 && c->RightTrigger().value>200));
}
bool Joystick::TriggerUp(int key) {
    auto* c=GetController();
    return c && ((key==3 && c->LeftTrigger().value<50) ||
                 (key==4 && c->RightTrigger().value<50));
}

void Joystick::Update(float seconds) {
    if (!GetController()) return;
    idleTime+=seconds;
    if (duration>0) elapsed+=seconds;
    if (cooldown>0) {
        cooldown-=seconds;
        if (!(cooldown<2)) cooldown=2;
        if (cooldown<0) cooldown=0;
    }
    if (auto* pad=GetController()) pad->UpdateVibration();
    if (elapsed>duration) {
        KillVibrations();
        duration=elapsed=0;
    }
}

void Joystick::SetMotors(std::uint16_t left,std::uint16_t right) {
    if (auto* pad=GetController()) {
        if (!vibrationEnabled || cooldown!=0) left=right=0;
        pad->SetLeftVibrationMotorSpeed(left);
        pad->SetRightVibrationMotorSpeed(right);
    }
}
void Joystick::SetMotorRatios(float left,float right) {
    SetMotors(Motor(left),Motor(right));
}
void Joystick::KillVibrations() {
    SetMotors(0,0);
    cooldown=2;
}
void Joystick::Vibrate(std::uint16_t left,std::uint16_t right,float seconds) {
    if (seconds==0 || !vibrationEnabled || !(left || right)) {
        KillVibrations();
        return;
    }
    SetMotors(left,right);
    duration=seconds;
    elapsed=0;
}
void Joystick::CreateVibrationEffect(float left,float right,float seconds) {
    Vibrate(Motor(left),Motor(right),seconds);
}

void JoystickEvents::Insert(std::size_t at,const JoystickEvent& event) {
    constexpr std::size_t limit=0x03ffffff;
    auto size=events.size(),capacity=events.capacity();
    if (at>size) throw std::out_of_range("joystick event position");
    if (size>=limit) throw std::length_error("vector<T> too long");
    JoystickEvent copy=event;
    if (size==capacity) {
        auto growth=capacity+capacity/2;
        // Reallocation copy-constructs both sides, including state pointers.
        std::vector<JoystickEvent> expanded;
        expanded.reserve(growth>limit?size+1:std::max(growth,size+1));
        for (std::size_t i=0;i<at;++i) expanded.push_back(events[i]);
        expanded.push_back(copy);
        for (auto i=at;i<size;++i) expanded.push_back(events[i]);
        events.swap(expanded);
    } else if (at==size) {
        events.push_back(copy);
    } else {
        events.push_back(events.back());
        for (auto i=size-1;i>at;--i) events[i].Assign(events[i-1]);
        events[at].Assign(copy);
    }
}
void JoystickEvents::Append(const JoystickEvent& event) {
    if (events.size()==events.capacity()) Insert(events.size(),event);
    else events.push_back(event);
}
void JoystickEvents::PopFront() {
    if (events.empty()) return;
    for (std::size_t i=1;i<events.size();++i) events[i-1].Assign(events[i]);
    events.pop_back();
}

void Joystick::Queue(const JoystickEvent& input) {
    std::lock_guard guard(lock);
    auto& events=queue.Entries();
    if (input.type==Stick || input.type==Trigger) {
        for (auto& old:events) {
            if (old.type!=input.type) continue;
            if (input.type==Stick?old.stick==input.stick:old.trigger==input.trigger) {
                old.Assign(input);
                return;
            }
        }
    }
    // SC2 checks strictly greater than 32 before appending.
    if (events.size()<=32) queue.Append(input);
}
void Joystick::Enqueue(EventType type,int index,float time) {
    auto* pad=GetController();
    if (!pad) return;
    JoystickEvent e(Live(*pad));
    e.type=type;
    if (type>=Press && type<=Hold) e.button=index;
    if (type==Stick) e.stick=index;
    if (type==Trigger) e.trigger=index;
    e.time=time;
    Queue(e);
}

void Joystick::OnTimer(int id) {
    if (id==PollTimer) Poll();
    else if (id==DoubleClickTimer) doubleButton=-1;
    else if (id==HoldTimer && holdButton!=-1 && GetController()) {
        Enqueue(Hold,holdButton);
        holdButton=-1;
    }
}
void Joystick::Poll() {
    auto* device=all.Device();
    if (!handler || !device) return;
    if (auto changed=device->Poll()) {
        auto& context=device->GetContext();
        for (unsigned i=0;i<context.GetControllerCount();++i) {
            if (!(changed&(1u<<(i&31)))) continue;
            auto& c=context.GetController(i);
            auto& previous=c.GetPreviousControllerState();
            if (c.IsButtonDown(Pad::Start) || c.IsButtonDown(Pad::A) ||
                previous.buttons[Pad::Start] || previous.buttons[Pad::A]) {
                primary=int(i);
                break;
            }
        }
    }
    auto* pad=GetController();
    if (!pad) return;
    if (pad->JustConnected()) Enqueue(Connect);
    if (pad->IsConnected()) {
        for (int i=0;i<Pad::ButtonCount;++i) {
            auto button=Pad::CONTROLLER_BUTTON(i);
            if (pad->IsButtonPressed(button)) {
                if (holdButton==-1) {
                    holdButton=i;
                    if (startTimer) startTimer(HoldTimer,Milliseconds(holdMs),true);
                }
                if (doubleButton!=i) {
                    doubleButton=i;
                    if (startTimer) startTimer(DoubleClickTimer,Milliseconds(doubleClickMs),true);
                    Enqueue(Press,i);
                } else {
                    doubleButton=-1;
                    Enqueue(DoubleClick,i);
                }
            }
            if (pad->IsButtonReleased(button)) {
                Enqueue(Release,i);
                holdButton=-1;
            }
        }
        if (pad->LeftThumbstickChanged()) Enqueue(Stick,0);
        if (pad->RightThumbstickChanged()) Enqueue(Stick,1);
        if (pad->LeftTriggerChanged()) Enqueue(Trigger,0);
        if (pad->RightTriggerChanged()) Enqueue(Trigger,1);
    }
    if (pad->JustDisconnected()) Enqueue(Disconnect);
}

void Joystick::FlushInput() {
    {
        std::lock_guard guard(lock);
        auto& events=queue.Entries();
        while (!events.empty() && events.front().type && events.front().type<Connect)
            queue.PopFront();
    }
    if (auto* device=all.Device()) device->Refresh();
}
void Joystick::Deliver(JoystickEvent& event) {
    SetLiveState(*event.live);
    if (!mapper) {
        if (handler) handler(event);
    } else if (auto* pad=GetController()) {
        JoystickEvent output(Live(*pad));
        output.Assign(mapper->Remap(event));
        if (handler) handler(output);
    }
}
void Joystick::Dispatch() {
    bool empty;
    {
        std::lock_guard guard(lock);
        empty=queue.Entries().empty();
    }
    if (empty) {
        if (!idleSuppressed && idleTime>idleSeconds && idleTime-lastIdle>1 && GetController()) {
            lastIdle=idleTime;
            Enqueue(Idle,0,idleTime);
        }
    } else {
        if (idleTime>idleSeconds) Enqueue(Resume,0,idleTime);
        idleTime=lastIdle=0;
    }

    std::lock_guard guard(lock);
    auto& events=queue.Entries();
    // Handlers can enqueue more events. Dispatch only the original batch.
    auto count=events.size();
    while (count-- && !events.empty()) {
        auto event=events.front();
        queue.PopFront();
        Deliver(event);
    }
}

Joystick::Status Joystick::GetStatus() const {
    return {primary,all.Slot(),doubleButton,holdButton,captured,vibrationEnabled,
            duration,elapsed,cooldown,idleTime,lastIdle};
}
std::vector<JoystickEvent> Joystick::Pending() const {
    std::lock_guard guard(lock);
    return queue.Entries();
}
} // namespace Moho
