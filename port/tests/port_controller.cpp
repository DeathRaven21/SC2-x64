#include "gpg/Controller.h"
#include "float_fixture.h"
using Controller = gpg::ial::Controller;
using Button = Controller::CONTROLLER_BUTTON;
struct Pad final : Controller {
    using Controller::current_;
    using Controller::previous_;
    using Controller::axisDeadZone_;
    using Controller::triggerDeadZone_;
    using Controller::axisExponent_;
    using Controller::triggerExponent_;
    using Controller::CopyCurrentStateToPreviousState;
    using Controller::ApplyDeadZones;
    void ApplyExponential() { Controller::ApplyExponential(); }
    bool Poll() override { return false; }
    void UpdateVibration() override {}
};
static auto Power = gpg::ial::ControllerPower;
#include "controller_script.inc"
int main(int argc, char** argv) {
    return Run(argc > 1 ? std::atoi(argv[1]) : 16384);
}
