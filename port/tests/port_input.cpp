#include "input_fixture.h"
uint32_t PLAT_XInputGetState(uint32_t slot, PacketXI* p) { return ReadInput(slot,p); }
uint32_t PLAT_XInputSetState(uint32_t slot, VibrationXI* v) { return WriteInput(slot,v); }

struct Probe final : Controller {
    unsigned id;
    explicit Probe(unsigned v) : id(v) {}
    ~Probe() override { Released(id); }
    bool Poll() override { return true; }
    void UpdateVibration() override {}
};
static void ContextTest() {
    DeviceContext a(DeviceContext::XInput), empty;
    for (unsigned i = 1; i <= 7; ++i) a.AddController(new Probe(i));
    DeviceContext b(a), c;
    c = b;
    auto& ca = static_cast<const DeviceContext&>(a);
    std::printf("%u %u %u ", unsigned(empty.GetApi()), unsigned(c.GetApi()), c.GetControllerCount());
    for (unsigned i = 0; i < c.GetControllerCount(); ++i) {
        std::printf("%d%d", &a.GetController(i) == &b.GetController(i),
                    &ca.GetController(i) == &c.GetController(i));
    }
    b = empty;
    c = empty;
}
static bool Start(unsigned api) {
    DeviceContext ctx{DeviceContext::API(api)};
    auto p = Device::Create(ctx);
    if (p != Device::GetInstance() || bool(p) != Device::IsReady()) std::abort();
    if (p) std::printf("%u/%u/%u ", p->Status(), unsigned(p->GetContext().GetApi()), p->GetContext().GetControllerCount());
    return p;
}
static void Finish() {
    Device::Destroy();
    if (Device::GetInstance() || Device::IsReady()) std::abort();
}
static Controller& Pad(unsigned j) { return Device::GetInstance()->GetContext().GetController(j); }
static const State& Current(unsigned j) { return Pad(j).GetControllerState(); }
static const State& Previous(unsigned j) { return Pad(j).GetPreviousControllerState(); }
static void Request(unsigned j, uint16_t l, uint16_t r) {
    Pad(j).SetLeftVibrationMotorSpeed(l);
    Pad(j).SetRightVibrationMotorSpeed(r);
}
static uint32_t Poll() { return Device::GetInstance()->Poll(); }
static void Refresh() { Device::GetInstance()->Refresh(); }
static void Vibrate() { static_cast<DeviceXI*>(Device::GetInstance())->UpdateVibration(); }
#include "input_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? std::atoi(argv[1]) : 16384); }
