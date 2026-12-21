#include "../src/moho/ScriptState.h"
#include "../src/moho/UserCommandMode.h"
#include "worldcursor_fixture.h"
extern "C" {
#include <lua.h>
}

int main(int argc,char** argv) {
    using namespace worldcursor;
    Moho::ScriptState ui;
    auto* L=ui.Get();
    if (ui.Run(setup,"@cursor")) return 1;
    lua_pushinteger(L,42);
    U n=argc>1?std::atoi(argv[1]):1024;
    for (U i=0;i<n;++i) {
        Plan p(i);
        Moho::StartUserCursorText(L,p.xy[0],p.xy[1],p.text,p.color,p.seconds,p.centered);
        if (lua_gettop(L)!=1 || lua_tointeger(L,-1)!=42) return 2;
        lua_getglobal(L,"result");
        if (!lua_isstring(L,-1)) return 3;
        std::puts(lua_tostring(L,-1));
        lua_pop(L,1);
    }
    if (ui.Run("function import() return {StartCursorText=function() error('cursor') end} end",
               "@cursor")) return 4;
    Moho::StartUserCursorText(L,1,2,"ignored",0,1,false);
    if (lua_gettop(L)!=1 || lua_tointeger(L,-1)!=42) return 5;
    lua_pop(L,1);
}
