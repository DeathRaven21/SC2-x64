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
static void ShowControls() {
    for (unsigned p:{
        0x15269d0,0x15269d4,0x15269d8,0x15269dc,0x15269e0,0x15269e4,
        0x15269e8,0x15269ec,0x15269f0,0x15269f4,0x15269f8,0x15269fc,
        0x1526a00,0x1526a04,0x1526a08,0x1526a0c,0x1526a10,0x1526a14,
        0x1526a20,0x1526a24,0x1526a28,0x1526a2c,0x1526a30,0x1526a34,
        0x1526a38,0x1526a3c,
    }) floats::Print(*reinterpret_cast<const float*>(p));
    for (unsigned p:{
        0x18ca546,0x1526942,0x1526943,0x18ca547,0x1526a1c,0x18ca54c,
        0x18ca54d,0x18ca54e,0x18ca54f,0x18ca550,
    }) floats::Print(unsigned(*reinterpret_cast<const unsigned char*>(p)));
    std::puts("");
}
#include "../camera_script.inc"

static int Run(int count) {
    ClassicLocale32 locale;
    console32::SetupCommands();
    Call(0x1064620);
    for (unsigned p=0x10874e0;p<=0x1087e20;p+=0x40) Call(p);
    for (auto name:commandNames) {
        auto cmd=console32::FindCommand(name);
        if (!cmd) return 4;
        std::printf("%s %s\n",cmd->name,cmd->help);
    }
    int rc=Exercise(count);
    for (unsigned p=0x10ba470;p>=0x10b9d80;p-=0x30) Call(p);
    Call(0x109a1c0);
    for (auto name:commandNames) if (console32::FindCommand(name)) return 5;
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
