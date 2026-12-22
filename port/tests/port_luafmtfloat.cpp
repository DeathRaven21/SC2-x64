#include "../src/moho/ScriptState.h"
#include "luafmtfloat_fixture.h"
extern "C" {
#include <lua.h>
}

namespace luafmt {
struct Native {
    Moho::ScriptState vm;
    lua_State* L=vm.Get();
    Native() { if (vm.Run(Program(),"@format")) std::abort(); }
    std::string Format(float x) {
        lua_pushnumber(L,x);
        lua_setglobal(L,"x");
        if (vm.Run("r=build(x)","@format")) std::abort();
        lua_getglobal(L,"r");
        std::string text(lua_tostring(L,-1));
        lua_pop(L,1);
        return text;
    }
};
} // namespace luafmt

int main(int argc,char** argv) { return luafmt::Run<luafmt::Native>(argc,argv); }
