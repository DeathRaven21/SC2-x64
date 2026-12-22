#include "classic_locale.h"
#include "console.h"
#include "../projectilevars_fixture.h"

int main(int argc,char** argv) {
    using namespace projectilevars;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    console32::SetupCommands();
    for (auto addr:{0x108c4f0,0x108c530,0x108c570,0x108c5b0,0x108c640,0x108c680,0x108c6c0,0x108c700,0x108c740,0x108c780,0x108c7c0,0x108c800}) Call(addr);
    auto result=Check(argc,argv,[](unsigned i,bool first) {
        auto* command=console32::FindCommand(settings[i].name);
        if (!command || !command->value) std::abort();
        if (first) std::printf("%s %s\n",command->name,command->help);
        Show(i,reinterpret_cast<void*>(command->value));
    },console32::ExecuteCommand);
    for (auto addr:{0x10bd910,0x10bd8e0,0x10bd8b0,0x10bd880,0x10bd850,0x10bd820,0x10bd7f0,0x10bd7c0,0x10bd730,0x10bd700,0x10bd6d0,0x10bd6a0}) Call(addr);
    for (auto& setting:settings) if (console32::FindCommand(setting.name)) return 3;
    console32::FinishCommands();
    return result;
}
