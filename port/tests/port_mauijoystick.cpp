#include "mauicontrol_native.h"
#include "mauijoystick_fixture.h"
#include "../src/moho/MauiJoystickLua.h"
#include "../src/moho/Joystick.h"

namespace mauitest {
struct Pad : gpg::ial::Controller {
    bool Poll() override { Check(false);return false; }
    void UpdateVibration() override { Check(false); }
    void Sample(const CONTROLLER_STATE& c,const CONTROLLER_STATE& p) { current_=c;previous_=p; }
};
struct Device : gpg::ial::Device {
    gpg::ial::DeviceContext context;
    Device() { for (int j=0;j<4;++j) context.AddController(new Pad); }
    gpg::ial::DeviceContext& GetContext() override { return context; }
    U Status() const override { return 0; }
    U Poll() override { Check(false);return 0; }
    void Refresh() override { Check(false); }
};
struct Native : maui64::State {
    Device device;
    Moho::Joystick& joystick=Moho::Joystick::Get();
    Native() {
        joystick.UseDevice(&device);
        Moho::MAUI_RegisterJoystickMethods(vm.Get());
    }
    ~Native() { joystick.UseDevice(nullptr);joystick.Aggregate().Select(-1); }
    void Sample(unsigned j,const joymapper::State& current,const joymapper::State& previous) {
        static_cast<Pad&>(device.context.GetController(j)).Sample(current,previous);
    }
    void Slot(int index) { joystick.Aggregate().Select(index); }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::JoystickCases<mauitest::Native>(argc,argv); }
