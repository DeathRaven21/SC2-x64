#include "../src/moho/Console.h"
#include "../src/moho/LifeBarConsole.h"
#include "../src/moho/ThreadDispatch.h"
#include "lifebarvars_fixture.h"

int main(int argc,char** argv) {
    using namespace lifebarvars;
    using namespace Moho::draw;
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    auto& console=Moho::Console::Get();
    const void* values[]{
        &defaultLifeBars.style.height,
        &defaultLifeBars.style.width,
        &defaultLifeBars.style.distance,
        &defaultLifeBars.style.offset,
        &defaultLifeBars.enabled,
        &defaultLifeBars.nisEnabled,
        &defaultLifeBars.forceEnemy,
        &defaultLifeBars.names,
        &defaultLifeBars.nameColor,
        &defaultLifeBars.fontSize,
        &defaultLifeBars.fontFace,
        &defaultLifeBars.groups,
        &defaultLifeBars.groupColor,
        &defaultLifeBars.style.blinkRate,
        &defaultLifeBars.style.high,
        &defaultLifeBars.style.medium,
        &defaultLifeBars.style.low,
        &defaultLifeBars.style.highThreshold,
        &defaultLifeBars.style.lowThreshold,
        &defaultLifeBars.style.fuel,
        &defaultLifeBars.style.emptyFuel,
        &defaultLifeBars.style.shield,
        &defaultLifeBars.style.progress,
    };
    static_assert(std::size(values)==std::size(settings));
    return Check(argc,argv,[&](unsigned i,bool first) {
        auto* command=console.Find(settings[i].name);
        if (!command) std::abort();
        if (first) std::printf("%s %s\n",command->Name(),command->Help());
        if (settings[i].type=='s') std::printf("%s ",defaultLifeBars.fontFace.c_str());
        else Show(i,values[i]);
    },[&](const char* cmd) { console.Execute(cmd); });
}
