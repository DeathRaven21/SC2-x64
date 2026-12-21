#include "console.h"
#include "classic_locale.h"
#include "../clientcon_fixture.h"

namespace clientcon {
using namespace console32;
static void Output(U,const char* value) { std::printf("[%s]",value); }
struct Driver {
    Command* cmd;
    Driver() {
        Call(0x106a700);
        cmd=FindCommand("client_receivedbeatdelay");
        if (!cmd || cmd->value!=0x152770c) std::abort();
    }
    ~Driver() {
        Call(0x10a1d20);
        if (FindCommand("client_receivedbeatdelay")) std::abort();
    }
    const char* Name() { return cmd->name; }
    const char* Help() { return cmd->help; }
    float Value() { return *reinterpret_cast<float*>(cmd->value); }
    void Run(const char* text) { ExecuteCommand(text); }
};
} // namespace clientcon
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    console32::SetupCommands();
    console32::Handler handler(1,clientcon::Output);
    handler.Add();
    int result=clientcon::Run<clientcon::Driver>(argc>1?std::atoi(argv[1]):36);
    console32::FinishCommands();
    return result;
}
