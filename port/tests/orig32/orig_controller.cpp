#include "orig32.h"
#include "../float_fixture.h"
#include "../../include/gpg/Controller.h"
using Controller = gpg::ial::Controller;
using State = Controller::CONTROLLER_STATE;
using Axis = Controller::CONTROLLER_AXIS;
using Trigger = Controller::CONTROLLER_TRIGGER;
using Speed = Controller::CONTROLLER_VIBRATION_MOTOR_SPEED;
using Button = Controller::CONTROLLER_BUTTON;
struct Pad {
    uint32_t vf;
    State current_, previous_;
    int16_t axisDeadZone_;
    uint8_t triggerDeadZone_;
    float axisExponent_, triggerExponent_;
    Pad() {
        std::memset(static_cast<void*>(this), 0x62, sizeof *this);
        if (Call(0xb93ac0, {0,P(this)}) != P(this) || vf != 0x13a6c2c) std::abort();
    }
    Pad(const Pad& other) {
        if (Call(0xb936a0, {0,P(this)}, {P(&other)}) != P(this) || vf != 0x13a6c2c) std::abort();
    }
    Pad& operator=(const Pad& other) {
        if (Call(0xb936f0, {0,P(this)}, {P(&other)}) != P(this)) std::abort();
        return *this;
    }
    ~Pad() {
        vf = 0;
        Call(0xb93b30, {0,P(this)});
        if (vf != 0x13a6c2c) std::abort();
    }
    bool WasAnyButtonPressed() const { return Call(0xb93b40, {0,P(this)}) & 255; }
    bool WasAnyButtonReleased() const { return Call(0xb93b60, {0,P(this)}) & 255; }
    bool IsAnyButtonDown() const { return Call(0xb93b80, {0,P(this)}) & 255; }
    bool IsButtonPressed(Button b) const { return Call(0xb93ba0, {0,P(this)}, {unsigned(b)}) & 255; }
    bool IsButtonReleased(Button b) const { return Call(0xb93bc0, {0,P(this)}, {unsigned(b)}) & 255; }
    bool IsButtonDown(Button b) const { return Call(0xb93be0, {0,P(this)}, {unsigned(b)}) & 255; }
    bool IsButtonUp(Button b) const { return Call(0xb93bf0, {0,P(this)}, {unsigned(b)}) & 255; }
    const Axis& LeftThumbstick() const { return *reinterpret_cast<const Axis*>(Call(0xb93c00, {0,P(this)})); }
    const Axis& RightThumbstick() const { return *reinterpret_cast<const Axis*>(Call(0xb93c10, {0,P(this)})); }
    const Trigger& LeftTrigger() const { return *reinterpret_cast<const Trigger*>(Call(0xb93c20, {0,P(this)})); }
    const Trigger& RightTrigger() const { return *reinterpret_cast<const Trigger*>(Call(0xb93c30, {0,P(this)})); }
    const Speed& LeftVibrationMotorSpeed() const { return *reinterpret_cast<const Speed*>(Call(0xb93c40, {0,P(this)})); }
    const Speed& RightVibrationMotorSpeed() const { return *reinterpret_cast<const Speed*>(Call(0xb93c50, {0,P(this)})); }
    void SetLeftVibrationMotorSpeed(unsigned b) { Call(0xb93c60, {0,P(this)}, {unsigned(b)}); }
    void SetRightVibrationMotorSpeed(unsigned b) { Call(0xb93c80, {0,P(this)}, {unsigned(b)}); }
    bool LeftThumbstickChanged() const { return Call(0xb93ca0, {0,P(this)}) & 255; }
    bool RightThumbstickChanged() const { return Call(0xb93cc0, {0,P(this)}) & 255; }
    bool LeftTriggerChanged() const { return Call(0xb93ce0, {0,P(this)}) & 255; }
    bool RightTriggerChanged() const { return Call(0xb93cf0, {0,P(this)}) & 255; }
    bool IsConnected() const { return Call(0xb93d00, {0,P(this)}) & 255; }
    bool JustConnected() const { return Call(0xb93d10, {0,P(this)}) & 255; }
    bool JustDisconnected() const { return Call(0xb93d30, {0,P(this)}) & 255; }
    void SetConnectedStateTo(unsigned b) { Call(0xb93d50, {0,P(this)}, {unsigned(b)}); }
    const State& GetControllerState() const { return *reinterpret_cast<const State*>(Call(0xb93d60, {0,P(this)})); }
    const State& GetPreviousControllerState() const { return *reinterpret_cast<const State*>(Call(0xb93d70, {0,P(this)})); }
    void CopyCurrentStateToPreviousState() { Call(0xb93d80, {0,P(this)}); }
    void ApplyDeadZones() { Call(0xb93da0, {0,P(this)}); }
    void ApplyExponential() { Call(0xb93ee0, {0,P(this)}); }
};
static_assert(sizeof(Pad)==0x60);
static float Power(float v, float e) {
    return float(CallF(0xb93aa0, {}, {floats::Bits(v), floats::Bits(e)}));
}
#include "../controller_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Pad a;
    a.vf = 0;
    if (Call(0xb93760, {0,P(&a)}, {0}) != P(&a) || a.vf != 0x13a6c2c) return 3;
    return Run(argc > 1 ? std::atoi(argv[1]) : 16384);
}
