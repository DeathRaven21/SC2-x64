#include "../src/moho/LuaGameLibraries.h"
#include "../src/moho/ScriptState.h"
#include "gamelibs_fixture.h"
extern "C" {
#include <lua.h>
}

struct Native {
    Moho::ScriptState vm;
    lua_State* L=vm.Get();
    Native() { Moho::RegisterGameLibraries(L); }
    void Eval(const char* code) {
        if (vm.Run(code,"@gamelibs") || lua_gettop(L)) {
            std::fprintf(stderr,"Lua failure: %s\n",lua_tostring(L,-1));
            std::abort();
        }
    }
    std::string Result() {
        lua_getglobal(L,"result");
        std::string result=lua_tostring(L,-1);
        lua_pop(L,1);
        return result;
    }
};
int main(int argc,char** argv) { return gamelibs::Run<Native>(argc,argv); }
