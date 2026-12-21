#include "../src/moho/ScriptState.h"
#include "../src/moho/UserCommandMode.h"
#include "worldmode_fixture.h"
extern "C" {
#include <lua.h>
}

int main(int argc,char** argv) {
    using namespace worldmode;
    using namespace Moho;
    ScriptState ui;
    auto* L=ui.Get();
    if (ui.Run(setup,"@modes")) return 1;
    lua_pushinteger(L,42);
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        auto current=GetUserCommandMode(L);
        auto copy=current;
        StartUserCommandMode(L,current);
        current={};
        lua_gc(L,LUA_GCCOLLECT,0);
        StartUserCommandMode(L,copy);
        if (i&1) StopUserCursorText(L);
        if (lua_gettop(L)!=1 || lua_tointeger(L,-1)!=42) return 2;
        lua_getglobal(L,"result");
        if (!lua_isstring(L,-1)) return 3;
        std::puts(lua_tostring(L,-1));
        lua_pop(L,1);
    }
    if (ui.Run(R"lua(
        local function fail() error('command failed') end
        function import()
            return {GetCommandMode=fail,StartCommandMode=fail,StopCursorText=fail}
        end
    )lua","@errors")) return 4;
    auto empty=GetUserCommandMode(L);
    if (!empty.name.empty() || empty.data.State()) return 5;
    StartUserCommandMode(L,empty);
    StopUserCursorText(L);
    if (lua_gettop(L)!=1 || lua_tointeger(L,-1)!=42) return 6;
    lua_pop(L,1);
}
