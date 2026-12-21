#include "classic_locale.h"
#include "console.h"
#include "../indicatorvars_fixture.h"

int main(int argc,char** argv) {
    using namespace indicatorvars;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    console32::SetupCommands();
    for (auto addr:{0x108c850,0x108c890,0x108c8d0,0x1089db0,0x1089df0,
                    0x1089e30,0x1089e70,0x1089eb0,0x10921c0,0x1092550,0x108bbb0}) Call(addr);
    auto result=Check(argc,argv,[](unsigned i,bool first) {
        auto* command=console32::FindCommand(settings[i].name);
        if (!command || !command->value) std::abort();
        if (first) std::printf("%s %s\n",command->name,command->help);
        Show(i,reinterpret_cast<void*>(command->value));
    },console32::ExecuteCommand);
    for (auto addr:{0x10bcf40,0x10c0490,0x10c0360,0x10bbbf0,0x10bbbc0,0x10bbb90,
                    0x10bbb60,0x10bbb30,0x10bd9c0,0x10bd990,0x10bd960}) Call(addr);
    for (auto& setting:settings) if (console32::FindCommand(setting.name)) return 3;
    console32::FinishCommands();
    return result;
}
