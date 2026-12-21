#pragma once
#include <cstdint>

namespace gpg::ial {

class Controller {
public:
    enum CONTROLLER_BUTTON {
        Start, Back, A, B, X, Y, LeftShoulder, RightShoulder,
        Up, Down, Left, Right, LeftThumb, RightThumb, ButtonCount
    };
    struct CONTROLLER_AXIS { int16_t x, y; };
    struct CONTROLLER_TRIGGER { uint8_t value; };
    struct CONTROLLER_VIBRATION_MOTOR_SPEED { uint16_t speed; };
    struct CONTROLLER_STATE {
        uint8_t buttons[ButtonCount];
        CONTROLLER_AXIS left, right;
        CONTROLLER_TRIGGER leftTrigger, rightTrigger;
        CONTROLLER_AXIS rawLeft, rawRight;
        CONTROLLER_TRIGGER rawLeftTrigger, rawRightTrigger;
        CONTROLLER_VIBRATION_MOTOR_SPEED leftMotor, rightMotor;
        bool vibrationPending, connected;
    };

    Controller() = default;                                // 0xb93ac0
    Controller(const Controller&) = default;               // 0xb936a0
    Controller& operator=(const Controller&) = default;    // 0xb936f0
    virtual ~Controller() = default;                       // 0xb93b30, deleting forms 0xb93740 / 0xb93760
    virtual bool Poll() = 0;
    virtual void UpdateVibration() = 0;

    bool WasAnyButtonPressed() const;
    bool WasAnyButtonReleased() const;
    bool IsAnyButtonDown() const;
    bool IsButtonPressed(CONTROLLER_BUTTON b) const;
    bool IsButtonReleased(CONTROLLER_BUTTON b) const;
    bool IsButtonDown(CONTROLLER_BUTTON b) const;
    bool IsButtonUp(CONTROLLER_BUTTON b) const;
    const CONTROLLER_AXIS& LeftThumbstick() const { return current_.left; }             // 0xb93c00
    const CONTROLLER_AXIS& RightThumbstick() const { return current_.right; }           // 0xb93c10
    const CONTROLLER_TRIGGER& LeftTrigger() const { return current_.leftTrigger; }      // 0xb93c20
    const CONTROLLER_TRIGGER& RightTrigger() const { return current_.rightTrigger; }    // 0xb93c30
    const CONTROLLER_VIBRATION_MOTOR_SPEED& LeftVibrationMotorSpeed() const { return current_.leftMotor; } // 0xb93c40
    const CONTROLLER_VIBRATION_MOTOR_SPEED& RightVibrationMotorSpeed() const { return current_.rightMotor; } // 0xb93c50
    void SetLeftVibrationMotorSpeed(uint16_t);
    void SetRightVibrationMotorSpeed(uint16_t);
    bool LeftThumbstickChanged() const;
    bool RightThumbstickChanged() const;
    bool LeftTriggerChanged() const;
    bool RightTriggerChanged() const;
    bool IsConnected() const { return current_.connected; }                              // 0xb93d00
    bool JustConnected() const { return current_.connected && !previous_.connected; }      // 0xb93d10
    bool JustDisconnected() const { return !current_.connected && previous_.connected; }   // 0xb93d30
    void SetConnectedStateTo(bool c) { current_.connected = previous_.connected = c; }    // 0xb93d50
    const CONTROLLER_STATE& GetControllerState() const { return current_; }               // 0xb93d60
    const CONTROLLER_STATE& GetPreviousControllerState() const { return previous_; }       // 0xb93d70

protected:
    void CopyCurrentStateToPreviousState() { previous_ = current_; }                      // 0xb93d80
    void ApplyDeadZones();
    void ApplyExponential();

    CONTROLLER_STATE current_{}, previous_{};
    int16_t axisDeadZone_ = 0x1eb8;
    uint8_t triggerDeadZone_ = 0x3d;
    float axisExponent_ = 0.35f, triggerExponent_ = 0.45f;

private:
    static void ApplyDeadZone(int16_t, int16_t&);
    static void ApplyDeadZone(uint8_t, uint8_t&);
    static void ApplyExponential(float, int16_t&);
    static void ApplyExponential(float, uint8_t&);
};
static_assert(sizeof(Controller::CONTROLLER_STATE) == 40);

float ControllerPower(float base, float exponent); // 0xb93aa0

} // namespace gpg::ial
