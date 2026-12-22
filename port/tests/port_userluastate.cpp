#include "../src/moho/UserLuaConsole.h"
#include "../src/moho/ScrDiskWatcher.h"
#include "../src/moho/ThreadDispatch.h"
#include "userluastate_fixture.h"
extern "C" {
#include <lua.h>
}

namespace userluastate {
using namespace Moho;
struct Handler final : IConOutputHandler {
    void Output(const char* s) override { std::printf("[%s]",s); }
};
struct Form final : CScrLuaInitForm {
    unsigned id;
    Form(LuaInitGroup& group,unsigned id)
        : CScrLuaInitForm(group,"name","class","help"),id(id) {}
    void Apply(lua_State* L) const override {
        auto& state=UserLuaConsole::Current();
        Check(state.Initialized() && state.Get()==L);
        Applied(id,state.groups.core.Initialized(),state.groups.user.Initialized());
    }
};
struct Host {
    UserLuaState state;
    UserLuaConsole::Scope active{state};
    Console registry;
    UserLuaConsole command{registry};
    Form a{state.groups.core,1},b{state.groups.core,2},c{state.groups.user,3};
    CDiskWatchHost& watch;
    explicit Host(CDiskWatchHost& w):state(&w),watch(w) {
        auto* cmd=registry.Find("lua");
        Check(cmd);
        std::printf("%s %s\n",cmd->Name(),cmd->Help());
    }
    bool Ready() {
        Check((!watch.Empty())==state.Initialized());
        Check(ScrDiskWatcherTask::InstanceCount()==int(state.Initialized()));
        return state.Initialized();
    }
    void Execute(const char* s) { registry.Execute(s); }
    void Tick() { state.Tick(); }
    void Verify(const std::string& s) {
        auto& vm=state.VM();
        Check(state.Get()==vm.Get() && !lua_gettop(vm.Get()));
        Check(!vm.Run(s,"@fixture") && !lua_gettop(vm.Get()));
    }
};
} // namespace userluastate

int main(int argc,char** argv) {
    using namespace userluastate;
    MainThreadDispatcher().RegisterCurrentThread();
    Handler handler;
    AddConsoleOutputHandler(handler);
    CDiskWatchHost watch;
    {
        Host h(watch);
        {
            UserLuaState other(&watch);
            UserLuaConsole::Scope nested(other);
            Check(&UserLuaConsole::Current()==&other);
        }
        Check(&UserLuaConsole::Current()==&h.state);
        Run(h,argc>1?std::atoi(argv[1]):1024);
    }
    Check(watch.Empty() && !ScrDiskWatcherTask::InstanceCount());
    RemoveConsoleOutputHandler(handler);
}
