#include "../src/moho/ResourceConsole.h"
#include "../src/moho/ThreadDispatch.h"
#include "float_fixture.h"
#include <system_error>

namespace resourceconsole {
using namespace Moho;
struct Handler final : IConOutputHandler {
    void Output(const char* text) override { std::printf("[%s]",text); }
};
static void Execute(const char* line) { Console::Get().Execute(line); }
static void Status() {
    auto& settings=ResourceSettings::Get();
    std::printf(" %d %d %08x %d\n",settings.spewLoadSpam.load(),settings.enablePrefetching.load(),
                floats::Bits(settings.activityDelay.load()),settings.afterPrefetchDelay.load());
}
} // namespace resourceconsole
#include "resourceconsole_script.inc"
int main(int argc,char** argv) {
    using namespace Moho;
    const std::error_category* categories[]={&std::system_category(),&std::generic_category(),
        &std::generic_category(),&std::generic_category(),&std::system_category()};
    if (categories[0]!=categories[4] || categories[1]!=categories[2] ||
        categories[2]!=categories[3] || categories[0]==categories[1]) return 3;
    MainThreadDispatcher().RegisterCurrentThread();
    resourceconsole::Handler handler;
    AddConsoleOutputHandler(handler);
    Console local;
    ResourceSettings settings;
    {
        ResourceCommands scope(local,settings);
        for (auto name:resourceconsole::names) {
            auto* cmd=Console::Get().Find(name);
            if (!cmd || !local.Find(name)) return 4;
            std::printf("%s [%s]\n",cmd->Name(),cmd->Help());
        }
        local.Execute("res_EnablePrefetching off");
        if (settings.enablePrefetching || !ResourceSettings::Get().enablePrefetching) return 6;
    }
    for (auto name:resourceconsole::names) if (local.Find(name)) return 5;
    resourceconsole::Run(argc>1 ? std::atoi(argv[1]) : 1024);
}
