#include "../src/moho/LuaPath.h"
#include "../src/moho/ScriptState.h"
#include "luapath_fixture.h"
extern "C" {
#include <lua.h>
}

namespace luapath {
struct Native {
    Moho::ScriptState vm;
    Moho::LuaObject root;
    Native() {
        Check(!vm.Run(data,"@fixture"));
        auto* L=vm.Get();
        lua_getglobal(L,"root");
        root=Moho::LuaObject(L,-1);
        lua_pop(L,1);
        // Avoid indexing a scalar when a path is malformed.
        Check(Lookup("0000.1")=="nil=nil" && Lookup("2.4")=="nil=nil");
    }
    bool Parse(const char* key,float& value) { return Moho::LuaPathNumber(key,value); }
    std::string Lookup(const char* path) {
        auto* L=vm.Get();
        auto probe=Moho::LuaGetByName(root,path);
        Check(!lua_gettop(L) && probe.Push());
        lua_setglobal(L,"probe");
        probe.Release();
        Check(!vm.Run(inspect,"@fixture"));
        lua_getglobal(L,"result");
        std::string result=lua_tostring(L,-1);
        lua_pop(L,1);
        return result;
    }
};
} // namespace luapath
int main(int argc,char** argv) { return luapath::Run<luapath::Native>(argc,argv); }
