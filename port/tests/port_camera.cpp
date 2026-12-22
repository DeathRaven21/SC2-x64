#include "frustum_fixture.h"
#include "gpg/MatrixMultiply.h"
#include "../src/moho/CameraConsole.h"
#include "../src/moho/ThreadDispatch.h"
namespace cameras {
using namespace Moho;
using namespace Moho::draw;
using gpg::gal::MultiplyMatrices;
static float Clip() { return CameraMinNearClipNIS; }
static void Execute(const char* command) { Console::Get().Execute(command); }
#include "camera_script.inc"

static int Run(int count) {
    MainThreadDispatcher().RegisterCurrentThread();
    Console local;
    {
        CameraCommands handlers(local);
        for (auto name:{"cam_DefaultLOD","cam_FPSFOV","cam_MinNearClipNIS"}) {
            auto cmd=Console::Get().Find(name);
            if (!cmd || !local.Find(name)) return 3;
            std::printf("%s %s\n",cmd->Name(),cmd->Help());
        }
    }
    if (local.Find("cam_DefaultLOD") || local.Find("cam_FPSFOV") || local.Find("cam_MinNearClipNIS")) return 4;
    return Exercise(count);
}
}
int main(int argc,char** argv) { return cameras::Run(argc>1 ? std::atoi(argv[1]) : 512); }
