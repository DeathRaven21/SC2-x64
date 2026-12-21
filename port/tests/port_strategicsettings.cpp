#include "../src/moho/Console.h"
#include "../src/moho/StrategicSettings.h"
#include "../src/moho/ThreadDispatch.h"
#include "strategicsettings_fixture.h"

int main(int argc,char** argv) {
    using namespace strategicsettings;
    using namespace Moho::StrategicSettings;
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    auto& console=Moho::Console::Get();
    const void* values[]{
        &stretchCursorClumpRange,
        &zoomLowerBound,
        &viewClumping,
        &selectedAlpha,
        &unselectedAlpha,
        &alwaysVisible,
        &minUnits,
        &scaleToNumUnits,
        &scaleSmall,
        &scaleLarge,
        &smallUnits,
        &largeUnits,
        &freezeOnHover,
    };
    static_assert(std::size(values)==std::size(settings));
    return Check(argc,argv,[&](unsigned i,bool first) {
        auto* command=console.Find(settings[i].name);
        if (!command) std::abort();
        if (first) std::printf("%s %s\n",command->Name(),command->Help());
        Show(i,values[i]);
    },[&](const char* cmd) { console.Execute(cmd); });
}
