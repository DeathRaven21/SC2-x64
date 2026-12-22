#include "UserWorldInput.h"
#include "SimSaveDriver.h"

namespace Moho {
void UserWorldInput::Pause() {                                                 // 0xa89bf0
    pause.depth=int(unsigned(pause.depth)+1);
    if (pause.depth!=1) return;
    if (pad.thirdActive) {
        if (!pad.thirdBlock) {
            pad.thirdBlock=true;
            if (pause.localDriver) pause.localDriver->Hold();
        }
    } else {
        pause.beat=mOrders.driver.Pause();
        pad.secondActive=true;
        pad.secondBlock=true;
    }
    pause.changed.Notify(true);                                                // 0xa8f500
}

void UserWorldInput::Resume() {                                                // 0xa89ca0
    pause.depth=int(unsigned(pause.depth)-1);
    if (pause.depth>0) return;
    pause.depth=0;
    if (pad.thirdActive) {
        if (pad.thirdBlock) {
            pad.thirdBlock=false;
            if (pause.localDriver) pause.localDriver->Release();
        }
    } else {
        pause.beat=mOrders.driver.Resume();
        pad.secondActive=true;
        pad.secondBlock=false;
    }
    pause.changed.Notify(false);
}
} // namespace Moho
