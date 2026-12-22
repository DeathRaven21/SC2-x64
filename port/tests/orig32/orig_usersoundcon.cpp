#include "console.h"
#include "sound_mixer.h"

namespace usersoundcon {
using bvser32::Word;
static void Execute(const char* text) { console32::ExecuteCommand(text); }
static bool Flag(unsigned p) { return *reinterpret_cast<bool*>(p); }
static void Output(unsigned,const char* text) { std::printf("[%s]",text); }
static void Status() {
    std::printf(" %d:%08x:%d%d:%08x:%08x\n",Flag(0x18ca64c),Word(0x1526568),
                Flag(0x18ca64d),Flag(0x15205b6),Word(0x152656c),Word(0x1526570));
}
} // namespace usersoundcon
#include "../usersoundcon_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    soundtest::System system;
    soundtest::Init(system);
    console32::SetupCommands();
    console32::Handler handler(1,usersoundcon::Output);
    handler.Add();
    for (unsigned a=0x108da60;a<=0x108dba0;a+=0x40) Call(a);
    Call(0x108dcf0);
    for (auto name:usersoundcon::names) {
        auto* cmd=console32::FindCommand(name);
        if (!cmd) return 3;
        std::printf("%s [%s]\n",cmd->name,cmd->help);
    }
    usersoundcon::Run(argc>1?std::atoi(argv[1]):1024);
    Call(0x10be610);
    for (unsigned a=0x10be5d0;a>=0x10be4e0;a-=0x30) Call(a);
    for (auto name:usersoundcon::names) if (console32::FindCommand(name)) return 4;
    soundtest::Finish();
    console32::FinishCommands();
}
