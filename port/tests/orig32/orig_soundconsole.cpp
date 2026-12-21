#include "console.h"
#include "classic_locale.h"
#include "../float_fixture.h"
namespace soundconsole {
static void Execute(const char* line) { console32::ExecuteCommand(line); }
static unsigned Read(unsigned address) { return *reinterpret_cast<unsigned*>(address); }
static bool Flag(unsigned address) { return *reinterpret_cast<bool*>(address); }
static void Status() {
    const unsigned m=Call(0x50fd20);
    std::printf(" %d%d%d%d%d:%08x:%d",Flag(0x18ca4ab),Flag(0x18ca4cc),Flag(0x1526abb),
                Flag(0x18ca4cd),Flag(0x18ca4ce),Read(0x152776c),Flag(0x1527723));
    for (unsigned i=0;i<4;++i) std::printf(" %08x",Read(m+0x80+4*i));
    std::putchar('\n');
}
static void Output(unsigned,const char* text) { std::printf("[%s]",text); }
} // namespace soundconsole
#include "../soundconsole_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    console32::SetupCommands();
    console32::Handler handler(1,soundconsole::Output);
    handler.Add();
    for (unsigned a=0x1066910;a<0x1066960;a+=16) Call(a);
    using soundconsole::Read;
    if (Read(0x18ce740)!=Read(0x18ce750) || Read(0x18ce744)!=Read(0x18ce748) ||
        Read(0x18ce748)!=Read(0x18ce74c) || Read(0x18ce744)==Read(0x18ce740)) return 6;
    for (unsigned a=0x1066960;a<0x1066b20;a+=64) Call(a);
    for (unsigned a=0x1066c50;a<0x1066e10;a+=64) Call(a);
    for (auto name:soundconsole::names) {
        auto* cmd=console32::FindCommand(name);
        if (!cmd) return 3;
        std::printf("%s [%s]\n",cmd->name,cmd->help);
    }
    soundconsole::Run(argc>1 ? std::atoi(argv[1]) : 1024);
    for (unsigned a=0x109c2b0;a>=0x109c190;a-=48) Call(a);
    for (unsigned a=0x109c0f0;a>=0x109bfd0;a-=48) Call(a);
    for (auto name:soundconsole::names) if (console32::FindCommand(name)) return 5;
    Call(0x109c120);
    console32::FinishCommands();
}
