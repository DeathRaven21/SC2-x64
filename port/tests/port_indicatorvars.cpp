#include "../src/moho/Console.h"
#include "../src/moho/IndicatorConsole.h"
#include "../src/moho/BuildOrderOverlay.h"
#include "../src/moho/ThreadDispatch.h"
#include "indicatorvars_fixture.h"

int main(int argc,char** argv) {
    using namespace indicatorvars;
    using namespace Moho::draw;
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    auto& console=Moho::Console::Get();
    const void* values[]{
        &defaultResourceIcons.enabled,
        &defaultResourceIcons.distance,
        &defaultResourceIcons.scale,
        &defaultIndicators.selectionMeshes,
        &defaultIndicators.cullVolume,
        &defaultIndicators.interpolatedSphere,
        &defaultIndicators.renderSpatialDB,
        &defaultIndicators.sessionSpatialDB,
        &defaultIndicators.freeCamera,
        &defaultIndicators.renderIconOverlays,
        &footprintMinThickness,
    };
    static_assert(std::size(values)==std::size(settings));
    return Check(argc,argv,[&](unsigned i,bool first) {
        auto* command=console.Find(settings[i].name);
        if (!command) std::abort();
        if (first) std::printf("%s %s\n",command->Name(),command->Help());
        Show(i,values[i]);
    },[&](const char* cmd) { console.Execute(cmd); });
}
