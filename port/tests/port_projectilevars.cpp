#include "../src/moho/Console.h"
#include "../src/moho/ProjectileConsole.h"
#include "../src/moho/ThreadDispatch.h"
#include "projectilevars_fixture.h"

int main(int argc,char** argv) {
    using namespace projectilevars;
    using namespace Moho::draw;
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    auto& console=Moho::Console::Get();
    const void* values[]{
        &defaultProjectileIndicators.trails,
        &defaultProjectileIndicators.trailColor,
        &defaultProjectileIndicators.halfWidth,
        &defaultProjectileIndicators.sampleInterval,
        &defaultProjectileIndicators.icons,
        &defaultProjectileIndicators.lod,
        &defaultProjectileIndicators.glow,
        &defaultProjectileIndicators.glowMin,
        &defaultProjectileIndicators.glowMax,
        &defaultProjectileIndicators.glowPeriod,
        &defaultProjectileIndicators.yellow,
        &defaultProjectileIndicators.scale480,
    };
    static_assert(std::size(values)==std::size(settings));
    return Check(argc,argv,[&](unsigned i,bool first) {
        auto* command=console.Find(settings[i].name);
        if (!command) std::abort();
        if (first) std::printf("%s %s\n",command->Name(),command->Help());
        Show(i,values[i]);
    },[&](const char* cmd) { console.Execute(cmd); });
}
