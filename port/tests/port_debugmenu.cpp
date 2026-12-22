#include "../src/moho/UserDebugConsole.h"
#include "../src/moho/SimConsoleCommands.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/ThreadDispatch.h"
#include "debugmenu_fixture.h"
extern "C" {
#include <lua.h>
}

namespace debugmenu {
using namespace Moho;
struct Player : IConOutputHandler,ISTIDriver {
    ScriptState vm;
    Console registry;
    SimConsoleContext view;
    UserDebugConsole commands{registry,view};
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
        AddConsoleOutputHandler(*this);
    }
    void Visit(bool session,float x,float y,const char* cmd) {
        Check(!vm.Run("trace=''","@fixture"));
        view.session=session?this:nullptr;
        view.pointerX=x;
        view.pointerY=y;
        registry.Execute(cmd);
        Check(!lua_gettop(view.lua));
        lua_getglobal(view.lua,"trace");
        std::printf(" <%s>",lua_tostring(view.lua,-1));
        lua_pop(view.lua,1);
    }
};
} // namespace debugmenu
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return debugmenu::Run<debugmenu::Player>(argc>1?std::atoi(argv[1]):512);
}
