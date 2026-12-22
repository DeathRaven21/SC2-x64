#include "../src/moho/UIConsole.h"
#include "../src/moho/SimConsoleCommands.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/ThreadDispatch.h"
#include "uiconsole_fixture.h"
extern "C" {
#include <lua.h>
}

namespace uiconsole {
using namespace Moho;
struct Player : IConOutputHandler,ISTIDriver {
    ScriptState vm;
    Console registry;
    SimConsoleContext view;
    UIConsole commands{registry,view};
    unsigned DoSimCommand(const SimConsoleRequest&) override { Check(false);return 0; }
    void Output(const char* s) override { Message(s); }
    Player() {
        Check(!vm.Run(setup,"@fixture"));
        view.lua=vm.Get();
        for (auto* name:names) {
            auto* c=registry.Find(name);
            Check(c && Console::Get().Find(name));
            std::printf("%s %s\n",c->Name(),c->Help());
        }
        Check(!vm.Run("fail=true","@fixture"));
        Check(!ShowEscapeDialog(view.lua) && !UpdateDisconnectDialog(view.lua));
        Check(!lua_gettop(view.lua));
        AddConsoleOutputHandler(*this);
    }
    void Begin(bool session,const char* mode) {
        Check(!vm.Run(mode,"@fixture"));
        view.session=session?this:nullptr;
    }
    void Visit(const char* cmd) {
        Check(!vm.Run("trace=''","@fixture"));
        if (cmd) registry.Execute(cmd);
        else {
            std::printf(" %d",ShowEscapeDialog(view.lua));
            std::printf(" %d",UpdateDisconnectDialog(view.lua));
        }
        Check(!lua_gettop(view.lua));
        lua_getglobal(view.lua,"trace");
        std::printf(" <%s>",lua_tostring(view.lua,-1));
        lua_pop(view.lua,1);
    }
};
} // namespace uiconsole
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return uiconsole::Run<uiconsole::Player>(argc>1?std::atoi(argv[1]):512);
}
