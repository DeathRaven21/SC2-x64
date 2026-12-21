#include "../src/moho/SoundConsole.h"
#include "../src/moho/ThreadDispatch.h"
#include "float_fixture.h"
#include <system_error>
namespace soundconsole {
using namespace Moho;
struct Handler : IConOutputHandler {
    void Output(const char* text) override { std::printf("[%s]",text); }
};
static void Execute(const char* line) { Console::Get().Execute(line); }
static void Status() {
    auto& m=SoundManager::Get();
    auto& c=m.settings;
    std::printf(" %d%d%d%d%d:%08x:%d",c.logEvents,c.logOverride,c.enforceVOLimit,c.disabled,c.verbose,
                floats::Bits(c.duckFadeTime),c.eventDelay);
    for (float value:m.compressor) std::printf(" %08x",floats::Bits(value));
    std::putchar('\n');
}
} // namespace soundconsole
#include "soundconsole_script.inc"
int main(int argc,char** argv) {
    using namespace Moho;
    const std::error_category* categories[]={&std::system_category(),&std::generic_category(),
        &std::generic_category(),&std::generic_category(),&std::system_category()};
    if (categories[0]!=categories[4] || categories[1]!=categories[2] ||
        categories[2]!=categories[3] || categories[0]==categories[1]) return 6;
    MainThreadDispatcher().RegisterCurrentThread();
    soundconsole::Handler handler;
    AddConsoleOutputHandler(handler);
    Console local;
    audio::Settings config;
    SoundManager manager(config);
    {
        SoundCommands scope(local,&manager);
        for (auto name:soundconsole::names) {
            auto* cmd=Console::Get().Find(name);
            if (!cmd || !local.Find(name)) return 3;
            std::printf("%s [%s]\n",cmd->Name(),cmd->Help());
        }
        local.Execute("snd_SetCompressorAttack 23.25");
        local.Execute("snd_LogOverride on");
        if (!config.logOverride || audio::Settings::Get().logOverride ||
            manager.compressor[1]!=23.25f || SoundManager::Get().compressor[1]!=75.f) return 4;
    }
    for (auto name:soundconsole::names) if (local.Find(name)) return 5;
    soundconsole::Run(argc>1 ? std::atoi(argv[1]) : 1024);
}
