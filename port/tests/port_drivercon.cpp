#include "../src/moho/SimDriverConsole.h"
#include "../src/moho/ThreadDispatch.h"
#include "drivercon_fixture.h"
namespace drivercon {
using namespace Moho;
struct Handler final : IConOutputHandler {
    void Output(const char* text) override { std::printf("[%s]",text); }
};
static Console registry;
struct Driver {
    std::unique_ptr<SimDriverConsole> commands=std::make_unique<SimDriverConsole>(registry);
    ~Driver() {
        commands.reset();
        for (auto* name:names) if (registry.Find(name)) std::abort();
    }
    void Describe(int i) {
        auto* cmd=registry.Find(names[i]);
        if (!cmd) std::abort();
        std::printf(" %s %s",cmd->Name(),cmd->Help());
        Trace();
    }
    void Trace() {
        std::printf(" %d/%d/%.3f/%d",int(SimDriverConsole::Interlocked),
                    SimDriverConsole::IssueThreadDebugLevel,double(SimDriverConsole::Lag),
                    SimDriverConsole::DebugDelay);
    }
    void Run(const char* text) { registry.Execute(text); }
};
} // namespace drivercon
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    drivercon::Handler handler;
    Moho::AddConsoleOutputHandler(handler);
    for (auto* name:drivercon::names) if (!Moho::Console::Get().Find(name)) return 3;
    return drivercon::Cases<drivercon::Driver>(argc>1?std::atoi(argv[1]):64);
}
