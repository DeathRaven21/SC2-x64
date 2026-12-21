#include "console.h"
#include "classic_locale.h"
#include "../float_fixture.h"

namespace resourceconsole {
static void Execute(const char* line) { console32::ExecuteCommand(line); }
static unsigned Read(unsigned address) { return *reinterpret_cast<unsigned*>(address); }
static void Status() {
    std::printf(" %d %d %08x %d\n",*reinterpret_cast<bool*>(0x18ca4aa),
                *reinterpret_cast<bool*>(0x1527770),Read(0x1527774),int(Read(0x18ca4b0)));
}
static void Output(unsigned,const char* text) { std::printf("[%s]",text); }
} // namespace resourceconsole
#include "../resourceconsole_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    console32::SetupCommands();
    console32::Handler handler(1,resourceconsole::Output);
    handler.Add();
    for (unsigned a=0x1065640;a<0x1065690;a+=16) Call(a);
    using resourceconsole::Read;
    if (Read(0x18cd670)!=Read(0x18cd680) || Read(0x18cd674)!=Read(0x18cd678) ||
        Read(0x18cd678)!=Read(0x18cd67c) || Read(0x18cd674)==Read(0x18cd670)) return 3;
    for (unsigned a=0x1065690;a<0x1065790;a+=64) Call(a);
    for (auto name:resourceconsole::names) {
        auto* cmd=console32::FindCommand(name);
        if (!cmd) return 4;
        std::printf("%s [%s]\n",cmd->name,cmd->help);
    }
    resourceconsole::Run(argc>1 ? std::atoi(argv[1]) : 1024);
    for (unsigned a=0x109b010;a>=0x109af80;a-=48) Call(a);
    for (auto name:resourceconsole::names) if (console32::FindCommand(name)) return 5;
    console32::FinishCommands();
}
