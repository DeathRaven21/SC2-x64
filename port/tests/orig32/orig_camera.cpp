#include "camera.h"
#include "../frustum_fixture.h"
#include "console.h"
#include "classic_locale.h"
#include <cmath>
namespace cameras {
using namespace camera32;
static Matrix4 MultiplyMatrices(const Matrix4& a,const Matrix4& b) {
    Matrix4 out;
    Call(0xfb9eca,{},{P(&out),P(&a),P(&b)});
    return out;
}
static float Clip() { return *reinterpret_cast<const float*>(0x1526a40); }
static void Execute(const char* command) { console32::ExecuteCommand(command); }
#include "../camera_script.inc"

static int Run(int count) {
    ClassicLocale32 locale;
    console32::SetupCommands();
    Call(0x1064620);
    Call(0x1087a20);
    Call(0x1087e20);
    for (auto name:{"cam_DefaultLOD","cam_FPSFOV","cam_MinNearClipNIS"}) {
        auto cmd=console32::FindCommand(name);
        if (!cmd) return 4;
        std::printf("%s %s\n",cmd->name,cmd->help);
    }
    int rc=Exercise(count);
    Call(0x10ba470);
    Call(0x10ba170);
    Call(0x109a1c0);
    if (console32::FindCommand("cam_DefaultLOD") || console32::FindCommand("cam_FPSFOV") ||
        console32::FindCommand("cam_MinNearClipNIS")) return 5;
    console32::FinishCommands();
    return rc;
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto multiply=dll ? GetProcAddress(dll,"D3DXMatrixMultiply") : nullptr;
    auto inverse=dll ? GetProcAddress(dll,"D3DXMatrixInverse") : nullptr;
    if (!multiply || !inverse) return 3;
    SetImport(0x10c5a64,reinterpret_cast<void*>(multiply));
    SetImport(0x10c5a78,reinterpret_cast<void*>(inverse));
    auto rc=cameras::Run(argc>1 ? std::atoi(argv[1]) : 512);
    FreeLibrary(dll);
    return rc;
}
