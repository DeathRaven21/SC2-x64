#include "frustum_fixture.h"
#include "gpg/MatrixMultiply.h"
#include "../src/moho/CameraConsole.h"
#include "../src/moho/CameraList.h"
#include "../src/moho/ThreadDispatch.h"
namespace cameras {
using namespace Moho;
using namespace Moho::draw;
using gpg::gal::MultiplyMatrices;
static float Clip() { return CameraMinNearClipNIS; }
static void Execute(const char* command) { Console::Get().Execute(command); }
static void ShowControls() {
    auto& c=*CameraList::Get().Find("WorldCamera");
    for (float v:{
        c.settings.nearZoom,c.settings.farZoom,c.settings.nearFov,
        c.settings.farFov,c.settings.nearPitch,c.settings.farPitch,
        c.settings.zoomAmount,c.settings.minimumRate,c.settings.zoomRate,
        c.controls.projectileTimeout,c.settings.spinSpeed,c.controls.panSpeed,
        c.controls.keyPanSpeed,c.controls.joyPanSpeed,c.shake.scale,
        c.tracking.entityBoxExpand,c.settings.minPitch,c.settings.extraWidth,
        c.settings.controllerNearZoom,c.controls.joyZoomSpeed,c.controls.joyNearPan,
        c.controls.joyMidPan,c.controls.joyFarPan,c.controls.joyDetach,
        c.controls.joyAcceleration,c.controls.minNearClip,
    }) floats::Print(v);
    for (bool v:{
        c.controls.zoomSlowDown,c.settings.spinPitch,c.settings.zoomToCursor,
        c.controls.fpsMode,c.controls.fixedDistance,c.settings.adjustClamp,
        c.controls.snapLine,c.controls.showStats,c.controls.showFocus,
        c.controls.showTarget,
    }) floats::Print(unsigned(v));
    std::puts("");
}
#include "camera_script.inc"

static int Run(int count) {
    MainThreadDispatcher().RegisterCurrentThread();
    Console local;
    {
        CameraCommands handlers(local);
        for (auto name:commandNames) {
            auto cmd=Console::Get().Find(name);
            if (!cmd || !local.Find(name)) return 3;
            std::printf("%s %s\n",cmd->Name(),cmd->Help());
        }
    }
    for (auto name:commandNames) if (local.Find(name)) return 4;
    CameraImpl c{256,256};
    CameraList::Get().Add(c);
    int result=Exercise(count);
    CameraList::Get().Remove(c);
    return result;
}
}
int main(int argc,char** argv) { return cameras::Run(argc>1 ? std::atoi(argv[1]) : 512); }
