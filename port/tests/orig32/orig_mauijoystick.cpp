#include "maui_control.h"
#include "joystick_host.h"
#include "../mauijoystick_fixture.h"

namespace mauitest {
struct Original : maui32::State {
    joystick32::Device device;
    U stick[0x94/4]{},all[0x64/4]{};
    Original() {
        bvser32::Word(0x18ebfe4)=P(stick);
        stick[0x3c/4]=P(all);
        Bind();
    }
    ~Original() { bvser32::Word(0x18ebfe4)=0; }
    void Sample(unsigned j,const joymapper::State& current,const joymapper::State& previous) {
        device.pads[j].current=current;
        device.pads[j].previous=previous;
    }
    void Slot(int index) { all[0x60/4]=U(index); }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    maui32::Prepare();
    Call(0xb661b0);
    for (unsigned fn=0x1086430;fn<=0x1086460;fn+=16) Call(fn);
    int result=mauitest::JoystickCases<mauitest::Original>(argc,argv);
    maui32::Finish();
    return result;
}
