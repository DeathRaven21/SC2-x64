#include "../src/moho/Console.h"
#include "../src/moho/StrategicIconConsole.h"
#include "../src/moho/ThreadDispatch.h"
#include "iconvars_fixture.h"

int main(int argc,char** argv) {
    using namespace iconvars;
    using namespace Moho::draw;
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    auto& console=Moho::Console::Get();
    const void* values[]{
        &defaultStrategicIcons.enabled,
        &defaultStrategicIcons.nisEnabled,
        &defaultStrategicIcons.blinkRate,
        &defaultStrategicIcons.blinkDuration,
        &defaultStrategicIcons.always,
        &defaultStrategicIcons.scale,
        &defaultStrategicIcons.clumpingIcons,
        &defaultStrategicIcons.useZoom,
        &defaultStrategicIcons.clumpingAlpha,
        &defaultStrategicIcons.zoomDistance,
    };
    static_assert(std::size(values)==std::size(settings));
    return Check(argc,argv,[&](unsigned i,bool first) {
        auto* command=console.Find(settings[i].name);
        if (!command) std::abort();
        if (first) std::printf("%s %s\n",command->Name(),command->Help());
        Show(i,values[i]);
    },[&](const char* cmd) { console.Execute(cmd); });
}
