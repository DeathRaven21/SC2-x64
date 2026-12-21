#include "navcontrol.h"
#include <optional>
#include "navlua_fixture.h"
#include "../src/moho/AiNavigatorLua.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace navlua {
using namespace Moho;
struct Driver {
    LuaInitGroups groups;
    AiNavigatorLuaBindings bindings{groups};
    ScriptState vm;
    lua_State* L=vm.Get();
    struct State final : Native { using Native::Native; };
    std::optional<State> t;
    static void Init() {
        LuaInitGroups groups;
        {
            AiNavigatorLuaBindings bindings(groups);
            gpg::SER_RunHelpers();
            for (auto* f=groups.sim.First();f;f=f->Next())
                std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        }
        Check(!groups.sim.First());
    }
    static void Finish() {
        Check(!CScriptObject::InstanceCount() && !CAiNavigatorImpl::InstanceCount());
    }
    void Run(const std::string& text) {
        if (vm.Run(text,"@fixture")) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
            std::abort();
        }
        Check(!lua_gettop(L));
    }
    void Attach(CScriptObject& object,const char* name) {
        lua_getglobal(L,name);
        Check(object.Attach(LuaObject(L,-1)));
        lua_settop(L,0);
    }
    Driver(NativeEngine& e,const Frame& d):t(std::in_place,e,d) {
        t->unit.mUnitVariable.mMovement=RULEUMT_Jump;
        t->unit.mUnitVariable.mPathMove=PMT_Air;
        t->a.mBucketId=0;
        CScriptObject::Register(L);
        for (U i=0;i<=U(d.index%2);++i) groups.sim.Apply(L);
        Check(lua_gettop(L)<=1);
        lua_settop(L,0);
        Run(program);
        t->nav.mTracked.Set(nullptr);
        Attach(t->nav,"current");
        Attach(t->target,"target");
    }
    void Snapshot() { t->Snapshot(); }
    void Close() {
        Run("probe=moho.navigator_methods.GetStatus bad(probe,{}) bad(probe,target)");
        t.reset();
        Run("bad(probe,current)");
        lua_getglobal(L,"result");
        std::printf("[%s]",lua_tostring(L,-1));
        lua_pop(L,1);
    }
};
} // namespace navlua
int main(int argc,char** argv) {
    return navlua::Cases<navcontrol::NativeEngine,navlua::Driver>(argc,argv);
}
