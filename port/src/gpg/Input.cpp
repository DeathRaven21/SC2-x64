#include "gpg/Input.h"

namespace gpg::ial {

// 0xb94070 releases controllers from the back.
DeviceContext::~DeviceContext() {
    while (!controllers_.empty()) controllers_.pop_back();
}

// 0xb94140
void DeviceContext::AddController(Controller* c) {
    controllers_.push_back(std::shared_ptr<Controller>(c));
}

static std::unique_ptr<Device> instance; // 0x18f3234

// 0xb94190 replaces the active device even on an unsupported API request.
Device* Device::Create(DeviceContext& context) {
    Destroy();
    if (context.GetApi() == DeviceContext::XInput)
        instance = std::make_unique<DeviceXI>(context);
    return instance.get();
}
void Device::Destroy() { instance.reset(); }          // 0xb94240
bool Device::IsReady() { return bool(instance); }     // 0xb94260
Device* Device::GetInstance() { return instance.get(); } // 0xb94270

// 0xb952e0 uses SC2's button order. Bits 10 and 11 are ignored.
void ControllerXI::Decode() {
    static constexpr uint8_t bits[ButtonCount]{4,5,12,13,14,15,8,9,0,1,2,3,6,7};
    for (unsigned i = 0; i < ButtonCount; ++i)
        current_.buttons[i] = (packet_.buttons >> bits[i]) & 1;
    current_.rawLeft = packet_.left;
    current_.rawRight = packet_.right;
    current_.rawLeftTrigger.value = packet_.leftTrigger;
    current_.rawRightTrigger.value = packet_.rightTrigger;
}

// 0xb953b0. Connection changes alone do not set the poll result. Keep the
// previous packet's buttons and positions on errors and repeated sequence IDs.
bool ControllerXI::Poll() {
    const uint32_t prev = packet_.number;
    const auto result = PLAT_XInputGetState(slot_, &packet_);
    CopyCurrentStateToPreviousState();
    current_.connected = result == 0;
    if (!current_.connected || prev == packet_.number) return false;
    Decode();
    current_.left = current_.rawLeft;
    current_.right = current_.rawRight;
    current_.leftTrigger = current_.rawLeftTrigger;
    current_.rightTrigger = current_.rawRightTrigger;
    ApplyDeadZones();
    return true;
}

// 0xb95420. A failed write still clears the request. A disconnected pad keeps it.
void ControllerXI::UpdateVibration() {
    if (!current_.connected || !current_.vibrationPending) return;
    vibration_ = {current_.leftMotor.speed, current_.rightMotor.speed};
    PLAT_XInputSetState(slot_, &vibration_);
    current_.vibrationPending = false;
}

// 0xb95460. Any controllers already in the supplied context come first.
DeviceXI::DeviceXI(const DeviceContext& context) : context_(context) {
    for (unsigned i = 0; i < 4; ++i) context_.AddController(new ControllerXI(i));
}
DeviceXI::~DeviceXI() { Reset(); }                    // 0xb95600
void DeviceXI::Reset() { context_ = DeviceContext(); } // 0xb956b0

// 0xb95740
uint32_t DeviceXI::Poll() {
    uint32_t changed = 0;
    for (unsigned i = 0; i < context_.GetControllerCount(); ++i)
        if (context_.GetController(i).Poll()) changed |= 1u << (i & 31);
    return changed;
}

// 0xb95790 (unused out-of-line loop, esi=this)
void DeviceXI::UpdateVibration() {
    for (unsigned i = 0; i < context_.GetControllerCount(); ++i)
        context_.GetController(i).UpdateVibration();
}

// 0xb957c0 primes both snapshots for each controller before restoring its
// previous connection status in both copies.
void DeviceXI::Refresh() {
    for (unsigned i = 0; i < context_.GetControllerCount(); ++i) {
        const bool connected = context_.GetController(i).IsConnected();
        context_.GetController(i).Poll();
        context_.GetController(i).Poll();
        context_.GetController(i).SetConnectedStateTo(connected);
    }
}

} // namespace gpg::ial
