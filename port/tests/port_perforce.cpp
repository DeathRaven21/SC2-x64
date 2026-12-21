#include "../src/moho/PerforceConsole.h"
#include "../src/moho/ThreadDispatch.h"
#include "perforce_fixture.h"
namespace p4 {
using namespace Moho;
struct Native : IConOutputHandler {
    Native() {
        Console c;
        {
            PerforceCommands p(c);
            if (!c.Find("p4_Edit") || !c.Find("p4_IsOpenedForEdit")) std::abort();
        }
        if (c.Find("p4_Edit") || c.Find("p4_IsOpenedForEdit")) std::abort();
        MainThreadDispatcher().RegisterCurrentThread();
        AddConsoleOutputHandler(*this);
    }
    void Show(const char* name) {
        auto* c=Console::Get().Find(name);
        if (!c) std::abort();
        std::printf("%s %s\n",c->Name(),c->Help());
    }
    void Output(const char* text) override { p4::Output(text); }
    void Execute(const char* s) { Console::Get().Execute(s); }
};
}
int main(int argc,char** argv) {
    return p4::Run<p4::Native>(argc>1 ? std::atoi(argv[1]) : 24);
}
