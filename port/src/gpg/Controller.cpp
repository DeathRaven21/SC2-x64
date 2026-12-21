#include "gpg/Controller.h"
#include <algorithm>
#include <cmath>

namespace gpg::ial {

// 0xb93b40, 0xb93b60, 0xb93b80
bool Controller::WasAnyButtonPressed() const {
    for (int i = 0; i < ButtonCount; ++i)
        if (IsButtonPressed(CONTROLLER_BUTTON(i))) return true;
    return false;
}
bool Controller::WasAnyButtonReleased() const {
    for (int i = 0; i < ButtonCount; ++i)
        if (IsButtonReleased(CONTROLLER_BUTTON(i))) return true;
    return false;
}
bool Controller::IsAnyButtonDown() const {
    for (auto down : current_.buttons) if (down) return true;
    return false;
}

// 0xb93ba0, 0xb93bc0, 0xb93be0, 0xb93bf0
bool Controller::IsButtonPressed(CONTROLLER_BUTTON b) const {
    return current_.buttons[b] && !previous_.buttons[b];
}
bool Controller::IsButtonReleased(CONTROLLER_BUTTON b) const {
    return !current_.buttons[b] && previous_.buttons[b];
}
bool Controller::IsButtonDown(CONTROLLER_BUTTON b) const { return current_.buttons[b] != 0; }
bool Controller::IsButtonUp(CONTROLLER_BUTTON b) const { return current_.buttons[b] == 0; }

// 0xb93c60, 0xb93c80
void Controller::SetLeftVibrationMotorSpeed(uint16_t v) {
    if (current_.leftMotor.speed != v) {
        current_.leftMotor.speed = v;
        current_.vibrationPending = true;
    }
}
void Controller::SetRightVibrationMotorSpeed(uint16_t v) {
    if (current_.rightMotor.speed != v) {
        current_.rightMotor.speed = v;
        current_.vibrationPending = true;
    }
}

// 0xb93ca0..0xb93cf0 use the original packet values even inside the dead zone.
bool Controller::LeftThumbstickChanged() const {
    return current_.rawLeft.x != previous_.rawLeft.x || current_.rawLeft.y != previous_.rawLeft.y;
}
bool Controller::RightThumbstickChanged() const {
    return current_.rawRight.x != previous_.rawRight.x || current_.rawRight.y != previous_.rawRight.y;
}
bool Controller::LeftTriggerChanged() const {
    return current_.rawLeftTrigger.value != previous_.rawLeftTrigger.value;
}
bool Controller::RightTriggerChanged() const {
    return current_.rawRightTrigger.value != previous_.rawRightTrigger.value;
}

// Both filters use -32767 on the negative side and +32768 on the positive.
// Saturating to +32768 stores 0x8000 in the signed short.
static int16_t ClampAxis(int v) {
    if (v >= 32768) return -32768;
    return static_cast<int16_t>(std::max(-32767, v));
}

// 0xb93e10. Avoid a zero divisor if given the maximum possible dead zone.
void Controller::ApplyDeadZone(int16_t d, int16_t& v) {
    int scaled = 0;
    if (v >= d) scaled = (v - d) * 32768 / (32768 - d);
    else if (v <= -d && d < 32767) scaled = (v + d) * -32767 / (d - 32767);
    v = ClampAxis(scaled);
}

// 0xb93e90
void Controller::ApplyDeadZone(uint8_t d, uint8_t& v) {
    v = v < d || d == 255 ? 0 : uint8_t((v - d) * 255 / (255 - d));
}

// 0xb93da0
void Controller::ApplyDeadZones() {
    ApplyDeadZone(axisDeadZone_, current_.left.x);
    ApplyDeadZone(axisDeadZone_, current_.left.y);
    ApplyDeadZone(axisDeadZone_, current_.right.x);
    ApplyDeadZone(axisDeadZone_, current_.right.y);
    ApplyDeadZone(triggerDeadZone_, current_.leftTrigger.value);
    ApplyDeadZone(triggerDeadZone_, current_.rightTrigger.value);
}

// 0xb93aa0, a float wrapper over the CRT's x87 power function.
float ControllerPower(float base, float exponent) {
    return float(std::pow(double(base), double(exponent)));
}

// 0xb93f50 and 0xb93fe0. The scale constants in memory are floats. All
// arithmetic after loading them is at double precision up to truncation.
void Controller::ApplyExponential(float e, int16_t& v) {
    const double unit = v * double(v > 0 ? 1.0f/32768.0f : -1.0f/32767.0f);
    const double scaled = std::pow(unit, 1.0 / e) * (v > 0 ? 32768 : -32767);
    v = ClampAxis(int(scaled));
}
void Controller::ApplyExponential(float e, uint8_t& v) {
    const double unit = v * double(1.0f/255.0f);
    const auto scaled = int(std::pow(unit, 1.0 / e) * 255);
    v = uint8_t(std::min(255, scaled));
}

// 0xb93ee0
void Controller::ApplyExponential() {
    ApplyExponential(axisExponent_, current_.left.x);
    ApplyExponential(axisExponent_, current_.left.y);
    ApplyExponential(axisExponent_, current_.right.x);
    ApplyExponential(axisExponent_, current_.right.y);
    ApplyExponential(triggerExponent_, current_.leftTrigger.value);
    ApplyExponential(triggerExponent_, current_.rightTrigger.value);
}

} // namespace gpg::ial
