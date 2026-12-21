#include "classic_locale.h"
#include "console.h"
#include "../strategicsettings_fixture.h"

int main(int argc,char** argv) {
    using namespace strategicsettings;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    console32::SetupCommands();
    for (auto addr:{0x1091710,0x1092580,0x1091c80,0x1091cb0,0x1091ce0,0x1091d10,0x1091d40,
                    0x1091d70,0x1091da0,0x1091dd0,0x1091e00,0x1091e30,0x1091e60}) Call(addr);
    auto result=Check(argc,argv,[](unsigned i,bool first) {
        auto* command=console32::FindCommand(settings[i].name);
        if (!command || !command->value) std::abort();
        if (first) std::printf("%s %s\n",command->name,command->help);
        Show(i,reinterpret_cast<void*>(command->value));
    },console32::ExecuteCommand);
    for (auto addr:{0x10c0220,0x10c0210,0x10c0200,0x10c01f0,0x10c01e0,0x10c01d0,0x10c01c0,
                    0x10c01b0,0x10c01a0,0x10c0190,0x10c0180,0x10c04a0,0x10bfff0}) Call(addr);
    for (auto& setting:settings) if (console32::FindCommand(setting.name)) return 3;
    console32::FinishCommands();
    return result;
}
