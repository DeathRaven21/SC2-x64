#include "camera_region.h"
#include "console.h"
#include "../camconsole_fixture.h"

namespace camconsole {
static void __cdecl Capture(const char* fmt,...) {
    va_list args;
    va_start(args,fmt);
    char text[512]{};
    _vsnprintf(text,sizeof(text)-1,fmt,args);
    va_end(args);
    std::printf("<%s>",text);
}
struct Player : Original {
    void Describe(const char* name) {
        auto* cmd=console32::FindCommand(name);
        Check(cmd);
        std::printf("%s %s\n",cmd->name,cmd->help);
    }
    void Execute(const char* command) { console32::ExecuteCommand(command); }
    void Record() {
        Original::Record();
        Print(Word(c+0x5e8+0x520));
        Print(Word(c+0x60+0x520));
    }
};
} // namespace camconsole

int main(int argc,char** argv) {
    return camregion::WithCamera(argc,argv,[](int n,char** args) {
        // Use the image's string interning with this live Lua VM.
        console32::PrepareOutput();
        HookJump(0xefdfec,reinterpret_cast<void*>(console32::IgnoreExit));
        Call(0x417a30);
        Call(0x420030);
        HookJump(0xb7d2b0,reinterpret_cast<void*>(camconsole::Capture));
        for (auto addr:{0x10880a0,0x10880e0,0x1088120,0x1088160}) Call(addr);
        int result=camconsole::RunCommands<camconsole::Player>(n,args);
        for (auto addr:{0x10ba5a0,0x10ba570,0x10ba540,0x10ba510}) Call(addr);
        for (auto name:camconsole::names) camref::Check(!console32::FindCommand(name));
        console32::FinishCommands();
        return result;
    });
}
