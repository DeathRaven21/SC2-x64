#include "console.h"
#include "classic_locale.h"
#include "../float_fixture.h"

namespace particlecommands {
static void Status() {
    std::printf("%d %08x\n",*reinterpret_cast<bool*>(0x1527771),*reinterpret_cast<unsigned*>(0x152777c));
}
static void Execute(const char* command) { console32::ExecuteCommand(command); }
} // namespace particlecommands
#include "../particlecommands_fixture.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    console32::SetupCommands();
    Call(0x10653d0);
    Call(0x1065410);
    for (auto name:{"ren_Beams","efx_ParticleWaterSurface"}) {
        auto* command=console32::FindCommand(name);
        if (!command) return 3;
        std::printf("%s %s\n",command->name,command->help);
    }
    auto result=particlecommands::Run(argc>1 ? std::atoi(argv[1]) : 512);
    Call(0x109ac80);
    Call(0x109ac50);
    if (console32::FindCommand("ren_Beams") || console32::FindCommand("efx_ParticleWaterSurface")) return 4;
    console32::FinishCommands();
    return result;
}
