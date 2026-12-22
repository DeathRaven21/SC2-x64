#pragma once
#include "JoyEventMapper.h"
#include "gpg/Input.h"
#include <functional>
#include <mutex>
#include <utility>
#include <vector>

namespace Moho {

// Uncaptured input merges the samples up to and including the first
// connected controller. A captured controller is addressed directly.
class ControllerAll final : public gpg::ial::Controller {
    gpg::ial::Device* device=nullptr;
    int slot=-1;
    static void Merge(CONTROLLER_STATE&,const CONTROLLER_STATE&);               // 0x9a32c0
public:
    void UseDevice(gpg::ial::Device* d) { device=d; }
    gpg::ial::Device* Device() const { return device?device:gpg::ial::Device::GetInstance(); }
    void Select(int index) { slot=index; }
    int Slot() const { return slot; }
    void Reset() { current_={};previous_={}; }
    void Include(const Controller&);
    Controller* Selected() const;
    bool Poll() override;                                                      // 0x9a3360
    void UpdateVibration() override;                                           // 0x9a3390
};

// Copy construction preserves the state pointer. Shifting a queued event
// instead writes through the pointer already in the destination slot.
class JoystickEvents {
    std::vector<JoystickEvent> events;
public:
    void Insert(std::size_t at,const JoystickEvent&);                           // 0x9a5050
    void Append(const JoystickEvent&);                                          // 0x9a4c90
    void PopFront();                                                           // 0x9a5510
    auto& Entries() { return events; }
    const auto& Entries() const { return events; }
};

class Joystick {
public:
    using Controller=gpg::ial::Controller;
    using State=Controller::CONTROLLER_STATE;
    using StartTimer=std::function<void(int id,int milliseconds,bool once)>;
    using Handler=std::function<void(JoystickEvent&)>;
    enum Timer { PollTimer=0, DoubleClickTimer=1, HoldTimer=2 };
    enum EventType { Press=1,Release,DoubleClick,Hold,Stick,Trigger,Connect,Disconnect,Idle,Resume };

    static Joystick& Get();                                                    // 0x9a31b0
    explicit Joystick(gpg::ial::Device* device=nullptr);
    void UseDevice(gpg::ial::Device* d) { all.UseDevice(d); }
    void SetMapper(const CJoyEventMapper* m) { mapper=m; }
    void ClearMapper(const CJoyEventMapper* prior) { if (mapper==prior) mapper=nullptr; }
    const CJoyEventMapper* Mapper() const { return mapper; }
    void SetHandler(Handler h,const void* owner=nullptr) {
        handler=std::move(h);
        handlerOwner=owner;
    }
    void ClearHandler(const void* owner) { if (handlerOwner==owner) SetHandler({}); }
    const void* HandlerOwner() const { return handlerOwner; }
    void SetTimers(StartTimer callback);
    void SetIdleSuppressed(bool flag) { idleSuppressed=flag; }
    void Bind(lua_State*);                                                     // 0x9a4730 through 0x9a4b80
    Controller* GetController();                                               // 0x9a3530
    ControllerAll& Aggregate() { return all; }
    void CapturePrimary();                                                     // 0x9a33e0
    void SetPrimary(int slot);                                                 // 0x9a3480
    void ReleasePrimary();                                                     // 0x9a34e0
    bool ButtonDown(int button);                                               // 0x9a4640
    bool ButtonReleased(int button);
    bool TriggerDown(int key);                                                 // 0x9a3c30
    bool TriggerUp(int key);                                                   // 0x9a3c80

    void Update(float seconds);                                                // 0x9a3930
    void Vibrate(std::uint16_t left,std::uint16_t right,float duration);        // 0x9a39f0
    void CreateVibrationEffect(float left,float right,float duration);
    void SetMotors(std::uint16_t left,std::uint16_t right);                     // 0x9a3ac0
    void SetMotorRatios(float left,float right);                               // 0x9a3b40
    void KillVibrations();                                                     // 0x9a3b90
    void DisableVibrations() { KillVibrations();vibrationEnabled=false; }
    void EnableVibrations() { vibrationEnabled=true; }

    void OnTimer(int id);                                                      // 0x9a3cc0, 0x9a3ce0, 0x9a3d50
    void Poll();
    void Queue(const JoystickEvent&);                                         // 0x9a41c0
    void FlushInput();                                                         // 0x9a4370
    void Dispatch();                                                           // 0x9a4420
    void SetLiveState(const State& state) { lastLive=state; }                  // 0xb284b0
    const State& LastLiveState() const { return lastLive; }
    struct Status {
        int primary,slot,doubleButton,holdButton;
        bool captured,vibrationEnabled;
        float duration,elapsed,cooldown,idleTime,lastIdle;
    };
    Status GetStatus() const;
    std::vector<JoystickEvent> Pending() const;

    float doubleClickMs=330,holdMs=600,idleSeconds=5;
private:
    ControllerAll all;
    bool captured=false,vibrationEnabled=true;
public:
    // Bound by the built-in console. Setting useJoystickInput by itself does
    // not create OS timers, which are supplied by the window host.
    bool idleSuppressed=false,useJoystickInput=false;
private:
    int primary=-1,doubleButton=-1,holdButton=-1;
    float duration=0,elapsed=0,cooldown=0,idleTime=0,lastIdle=0;
    State lastLive{};
    const CJoyEventMapper* mapper=nullptr;
    StartTimer startTimer;
    Handler handler;
    JoystickEvents queue;
    mutable std::recursive_mutex lock;
    const void* handlerOwner=nullptr;
    void Enqueue(EventType,int index=0,float time=0);
    void Deliver(JoystickEvent&);                                              // 0x9a4110
};
} // namespace Moho
