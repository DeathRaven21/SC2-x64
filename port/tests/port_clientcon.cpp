#include "../src/moho/ClientConsole.h"
#include "../src/moho/ThreadDispatch.h"
#include "clientcon_fixture.h"
namespace clientcon {
using namespace Moho;
struct Handler final : IConOutputHandler {
    void Output(const char* text) override { std::printf("[%s]",text); }
};
static Console registry;
struct Driver {
    std::unique_ptr<ClientConsole> commands=std::make_unique<ClientConsole>(registry);
    CConCommand* cmd=registry.Find("client_receivedbeatdelay");
    Driver() { if (!cmd) std::abort(); }
    ~Driver() {
        commands.reset();
        if (registry.Find("client_receivedbeatdelay")) std::abort();
    }
    const char* Name() { return cmd->Name(); }
    const char* Help() { return cmd->Help(); }
    float Value() { return ClientConsole::ReceivedBeatDelay; }
    void Run(const char* text) { registry.Execute(text); }
};
} // namespace clientcon
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    clientcon::Handler handler;
    Moho::AddConsoleOutputHandler(handler);
    if (!Moho::Console::Get().Find("client_receivedbeatdelay")) return 3;
    return clientcon::Run<clientcon::Driver>(argc>1?std::atoi(argv[1]):36);
}
