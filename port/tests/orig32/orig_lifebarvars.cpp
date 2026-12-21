#include "classic_locale.h"
#include "console.h"
#include "../lifebarvars_fixture.h"

int main(int argc,char** argv) {
    using namespace lifebarvars;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    console32::SetupCommands();
    for (auto addr:{0x108bc40,0x108bc80,0x108bcc0,0x108bd00,0x108bd40,0x108bd80,
                    0x108bdc0,0x108be80,0x108bec0,0x108bf00,0x108bf40,0x108bf60,
                    0x108bfa0,0x108bfe0,0x108c060,0x108c0e0,0x108c120,0x108c160,0x108c1a0,
                    0x108c1e0,0x108c220,0x108c260,0x108c2a0,0x108c2e0}) Call(addr);
    auto result=Check(argc,argv,[](unsigned i,bool first) {
        auto* command=console32::FindCommand(settings[i].name);
        if (!command || !command->value) std::abort();
        if (first) std::printf("%s %s\n",command->name,command->help);
        // Both selected font names fit the original inline string.
        if (settings[i].type=='s') std::printf("%s ",reinterpret_cast<const char*>(command->value+4));
        else Show(i,reinterpret_cast<void*>(command->value));
    },console32::ExecuteCommand);
    for (auto addr:{0x10bd4d0,0x10bd4a0,0x10bd470,0x10bd440,0x10bd410,0x10bd3e0,
                    0x10bd3b0,0x10bd380,0x10bd350,0x10bd2f0,0x10bd290,0x10bd260,
                    0x10bd230,0x10bd200,0x10bd1d0,0x10bd1a0,0x10bd170,0x10bd0e0,0x10bd0b0,
                    0x10bd080,0x10bd050,0x10bd020,0x10bcff0,0x10bcfc0}) Call(addr);
    for (auto& setting:settings) if (console32::FindCommand(setting.name)) return 3;
    console32::FinishCommands();
    return result;
}
