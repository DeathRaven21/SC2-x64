#include "aiinputlua_fixture.h"
#include "../src/moho/Entity.h"
#include "../src/moho/EntityScript.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace inputlua {
using namespace Moho;
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Entity actor;
    void Execute(const char* script) { Check(!vm.Run(script,"@inputlua")); }
    Native() {
        CScriptObject::Register(L);
        lua_settop(L,0);
        Execute(setup);
        lua_getglobal(L,"actor");
        Check(actor.CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
    }
    void Release(U index) {
        LuaObject refs[3]{actor.Get("IsReady"),actor.Get("GetShieldHealth"),actor.Get("flag")};
        for (U i=0;i<3;++i) {
            auto& ref=refs[(index+i)%3];
            ref.Release();
            Check(!ref.State());
            ref.Release();
        }
    }
    bool Ready() { return TestEntityMethod(actor,"IsReady"); }
    float Health() { return GetShieldHealth(actor); }
    void Clean() { Check(!lua_gettop(L) && !actor.CScriptObject::mWeakHead); }
    void CheckFailure() {
        Execute("actor.IsReady=broken actor.GetShieldHealth=broken");
        Check(!Ready() && Health()==0.f);
        Clean();
    }
};
} // namespace inputlua

int main(int argc,char** argv) {
    return inputlua::Run<inputlua::Native>(argc>1 ? std::atoi(argv[1]) : 512);
}
