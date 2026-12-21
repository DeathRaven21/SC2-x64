#pragma once
#include "Controller.h"
#include <memory>
#include <vector>

namespace gpg::ial {

// Layout passed to XInputGetState and XInputSetState, independent of pointer width.
struct PacketXI {
    uint32_t number;
    uint16_t buttons;
    uint8_t leftTrigger, rightTrigger;
    Controller::CONTROLLER_AXIS left, right;
};
struct VibrationXI { uint16_t left, right; };
static_assert(sizeof(PacketXI) == 16 && sizeof(VibrationXI) == 4);

class ControllerXI final : public Controller {
    uint32_t slot_;
    PacketXI packet_{};
    VibrationXI vibration_{};
    void Decode();
public:
    explicit ControllerXI(uint32_t slot) : slot_(slot) {} // inlined in 0xb95460
    ~ControllerXI() override = default;                   // 0xb952b0
    bool Poll() override;
    void UpdateVibration() override;
};

class DeviceContext {
public:
    enum API : uint32_t { None = 0, XInput = 1 };
    explicit DeviceContext(API api = None) : api_(api) {}                 // 0xb94050, 0xb93820
    DeviceContext(const DeviceContext&) = default;                         // 0xb937c0
    DeviceContext& operator=(const DeviceContext&) = default;              // 0xb937f0
    virtual ~DeviceContext();                                            // 0xb94070
    API GetApi() const { return api_; }
    unsigned GetControllerCount() const { return unsigned(controllers_.size()); } // 0xb94110
    Controller& GetController(unsigned i) { return *controllers_[i]; }            // 0xb94120
    const Controller& GetController(unsigned i) const { return *controllers_[i]; }// 0xb94130
    void AddController(Controller*); // takes ownership
private:
    API api_;
    // SC2 copies the vector of pointers. Keep their identity across copies and
    // release each controller only once when the final owner goes away.
    std::vector<std::shared_ptr<Controller>> controllers_;
};

class Device {
protected:
    Device() = default;                                 // 0xb938d0
public:
    Device(const Device&) = delete;
    Device& operator=(const Device&) = delete;
    virtual ~Device() = default;                        // 0xb938c0
    virtual DeviceContext& GetContext() = 0;
    virtual uint32_t Status() const = 0;
    virtual uint32_t Poll() = 0;
    virtual void Refresh() = 0;

    static Device* Create(DeviceContext& context);
    static void Destroy();
    static bool IsReady();
    static Device* GetInstance();
};

class DeviceXI final : public Device {
    uint32_t status_ = 0;
    DeviceContext context_;
    void Reset();
public:
    explicit DeviceXI(const DeviceContext&);
    ~DeviceXI() override;
    DeviceContext& GetContext() override { return context_; }  // 0xb95720
    uint32_t Status() const override { return status_; }       // 0xb95730
    uint32_t Poll() override;
    void UpdateVibration();
    void Refresh() override;
};

} // namespace gpg::ial

uint32_t PLAT_XInputGetState(uint32_t, gpg::ial::PacketXI*);      // 0x10c59fc
uint32_t PLAT_XInputSetState(uint32_t, gpg::ial::VibrationXI*);   // 0x10c5a00
