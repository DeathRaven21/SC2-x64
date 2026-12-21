#include "classic_locale.h"
#include "console.h"
#include "../iconvars_fixture.h"

int main(int argc,char** argv) {
    using namespace iconvars;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    console32::SetupCommands();
    for (auto addr:{0x108be00,0x108be40,0x108c020,0x108c0a0,0x108c320,
                    0x108c360,0x108c3a0,0x108c3e0,0x108c420,0x108c460}) Call(addr);
    auto result=Check(argc,argv,[](unsigned i,bool first) {
        auto* command=console32::FindCommand(settings[i].name);
        if (!command || !command->value) std::abort();
        if (first) std::printf("%s %s\n",command->name,command->help);
        Show(i,reinterpret_cast<void*>(command->value));
    },console32::ExecuteCommand);
    for (auto addr:{0x10bd5f0,0x10bd5c0,0x10bd590,0x10bd560,0x10bd530,
                    0x10bd500,0x10bd320,0x10bd2c0,0x10bd140,0x10bd110}) Call(addr);
    for (auto& setting:settings) if (console32::FindCommand(setting.name)) return 3;
    console32::FinishCommands();
    return result;
}
