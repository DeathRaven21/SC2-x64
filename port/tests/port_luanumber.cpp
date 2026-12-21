#include "float_fixture.h"
#include <string>
extern "C" {
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
}
static lua_State* L;
static std::string Write(float value) {
    lua_pushnumber(L,value);
    size_t length;
    const char* text=lua_tolstring(L,-1,&length);
    if (!text || lua_type(L,-1)!=LUA_TSTRING) std::abort();
    std::string result(text,length);
    lua_pop(L,1);
    return result;
}
static bool Read(const std::string& text,float& out) {
    lua_pushlstring(L,text.data(),text.size());
    bool success=lua_isnumber(L,-1)!=0;
    out=lua_tonumber(L,-1);
    lua_pop(L,1);
    return success;
}
#include "luanumber_script.inc"
int main(int argc,char** argv) {
    L=luaL_newstate();
    if (!L) return 2;
    luaopen_base(L);
    lua_settop(L,0);
    // Check lexical analysis, ordinary concatenation and base-library
    // functions in the VM in addition to exercising the direct C API.
    if (luaL_dostring(L,
        "assert(0xffffffff == -1 and 0x80000000 == -2147483648) "
        "assert(tostring(0.1) == '0.10000000149012') "
        "assert('x' .. 0.00001 == 'x9.9999997473788e-006') "
        "assert(tonumber('1.25D2') == 125 and tonumber('12\\0003') == nil) "
        "assert(tonumber('0xffffffff') == -1 and tonumber('1e+') == nil)")) {
        std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
        return 3;
    }
    Run(argc>1 ? unsigned(std::atoi(argv[1])) : 65536);
    lua_close(L);
}
