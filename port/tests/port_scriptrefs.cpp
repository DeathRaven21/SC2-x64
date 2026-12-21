#include "scriptrefs_fixture.h"
#include "../src/moho/CommandScript.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace scriptrefs {
using namespace Moho;
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    LuaObject meta[3];
    void Create(U i) {
        meta[i]=LuaRefMetatable(L);
        Check(lua_gettop(L)==1 && lua_isnil(L,1));
        std::printf("%d ",lua_gettop(L));
        Check(meta[i].Push());lua_setglobal(L,"meta");
        Check(!vm.Run(table,"@check"));
    }
    void Release(U i) {
        meta[i].Release();meta[i].Release();
        Check(!meta[i].State());
        for (auto& item:meta) if (item.State()) {
            Check(item.Push());lua_setglobal(L,"meta");
            Check(!vm.Run(table,"@check"));
        }
        std::printf("%u ",i);
    }
    void DropTask(bool callback) {
        lua_pop(L,1);
        CScriptObject* script=new CUnitScriptTask;
        Check(!vm.Run(callback?instance:"instance={}","@instance"));
        lua_getglobal(L,"instance");
        Check(script->Attach(LuaObject(L,-1)));
        lua_pop(L,1);
        ScopedWeakPtr<CScriptObject> weak(script);
        Check(weak.Get()==script);
        delete script;
        Check(!weak.Get() && (!callback || !vm.Run("assert(calls==1)","@result")));
        std::printf("%u %d",U(callback),lua_gettop(L));
    }
};
} // namespace scriptrefs
int main(int argc,char** argv) { return scriptrefs::Cases<scriptrefs::Native>(argc,argv); }
