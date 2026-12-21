#include "../src/moho/LuaTask.h"
#include "../src/moho/ScriptState.h"
#include "luatasks_fixture.h"
extern "C" {
#include <lua.h>
}

namespace luatasks {
using namespace Moho;

static int Delay(lua_State* state) { return lua_yield(state,lua_gettop(state)); }
struct Native {
    ScriptState state;
    lua_State* L=state.Get();
    CTaskStage stage;
    CScriptEvent event;
    Native() { CLuaTask::Register(L,stage); lua_register(L,"delay",Delay); }
    void Run(const std::string& code) {
        if (!state.Run(code,"@fixture") && !lua_gettop(L)) return;
        auto* message=lua_tostring(L,-1);
        std::fprintf(stderr,"luatasks: %s\n",message ? message : "top");
        std::abort();
    }
    void Attach() {
        lua_getglobal(L,"event");
        Check(event.Attach(LuaObject(L,-1)));
        lua_settop(L,0);
    }
    void Values() {
        Check(LuaIsMainThread(L));
        auto* co=lua_newthread(L);
        Check(!LuaIsMainThread(co));
        LuaObject pin(L,-1);
        lua_pop(L,1);
        for (int i=1;i<=8;++i) {
            Run("value=types["+std::to_string(i)+"]");
            lua_getglobal(L,"value");
            auto arg=LuaObject(L,-1).PushArgument(co);
            Check(arg.State()==co && arg.IsPresent() && lua_gettop(co)==i);
            lua_pop(L,1);
        }
        for (int i=-9;i<=9;++i) {
            LuaArgument arg(co,i);
            std::printf("%d %d %u %u %d\n",i,arg.Type(),unsigned(!arg.IsPresent()),
                        unsigned(arg.IsNumber()),arg.Thread()!=nullptr);
        }
        ScriptState other;
        Check(!pin.PushArgument(other.Get()).IsPresent() && !lua_gettop(other.Get()));
        Run("assert(not pcall(SuspendCurrentThread)) assert(not pcall(ForkThread,3))");
        Run("ForkThread(function() return 2.6 end)");
        Tick();
        Check(!stage.mRunning.Empty());
        Tick();
        Check(stage.mRunning.Empty());
        Run("ForkThread(function() WaitFor({}) end)");
        Tick();
        Check(stage.mRunning.Empty());
    }
    void Tick() { stage.Tick(); }
    void Set() { event.Set(true); }
    static void Counts() {
        Check(!CLuaTask::InstanceCount() && !CWaitForTask::InstanceCount() && !CScriptEvent::InstanceCount());
        Check(!TaskInstanceCount() && !TaskThreadInstanceCount() && !CScriptObject::InstanceCount());
    }
    void Show() {
        Check(!lua_gettop(L));
        lua_getglobal(L,"marks");
        std::printf(" %s:",lua_tostring(L,-1));
        lua_pop(L,1);
        for (bool wait:{false,true}) {
            auto* head=wait ? &stage.mWaiting : &stage.mRunning;
            unsigned count=0;
            for (auto* node=head->mNext;node!=head;node=node->mNext) {
                Check(++count<8);
                auto* th=static_cast<CTaskThread*>(node);
                std::printf("%c%d",wait?'w':'r',th->mPending);
                for (auto* task=th->mTaskTop;task;task=task->mNext) {
                    if (dynamic_cast<CWaitForTask*>(task)) std::printf("e");
                    else {
                        auto* luaTask=dynamic_cast<CLuaTask*>(task);
                        Check(luaTask && CLuaTask::Find(luaTask->State())==luaTask);
                        std::printf("l%d",luaTask->ArgumentCount());
                    }
                }
            }
        }
    }
};

static void Setup() {
    for (int i=5;i>=0;--i) {
        const auto& b=CLuaTask::Bindings[i];
        std::printf("%s %s\n",b.name,b.help);
    }
}
} // namespace luatasks

int main(int argc,char** argv) {
    luatasks::Setup();
    return luatasks::Run<luatasks::Native>(argc>1 ? std::atoi(argv[1]) : 256);
}
