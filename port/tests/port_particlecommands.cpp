#include "../src/moho/ParticleCommands.h"
#include "../src/moho/ThreadDispatch.h"
#include "float_fixture.h"

namespace particlecommands {
using namespace Moho;
static void Status() { std::printf("%d %08x\n",ParticleCommands::beams,floats::Bits(ParticleCommands::waterSurface)); }
static void Execute(const char* command) { Console::Get().Execute(command); }
} // namespace particlecommands
#include "particlecommands_fixture.h"

int main(int argc,char** argv) {
    using namespace Moho;
    MainThreadDispatcher().RegisterCurrentThread();
    Console local;
    {
        ParticleCommands variables(local);
        for (auto name:{"ren_Beams","efx_ParticleWaterSurface"}) {
            auto* command=Console::Get().Find(name);
            if (!command || !local.Find(name)) return 3;
            std::printf("%s %s\n",command->Name(),command->Help());
        }
    }
    if (local.Find("ren_Beams") || local.Find("efx_ParticleWaterSurface")) return 4;
    return particlecommands::Run(argc>1 ? std::atoi(argv[1]) : 512);
}
