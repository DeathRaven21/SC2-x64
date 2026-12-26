#include "float_fixture.h"
#include "../src/moho/SimPrecision.h"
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
    luaopen_math(L);
    lua_settop(L,0);
    {
        // Measured in a PC worker on the displacement of a debris plume.
        // Exercise the math library, VM opcode and constant folder separately.
        Moho::SimPrecision worker;
        if (luaL_dostring(L,
            "local x,y,z=2.04541016,1.8328476,0.499893188 "
            "assert(math.pow(x,2)==4.18370295 and x*x==4.18370247) "
            "assert(x^2==math.pow(x,2) and 2.04541016^2==x^2) "
            "assert(math.sqrt(x^2+y^2+z^2)==2.79158139) "
            "assert((-1.58926392)^2==2.52575994 and (-2)^3==-8) "
            "assert(0^0==1 and 0^2==0 and 0.25^0.5==0.5)")) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
            return 4;
        }
    }
    if (luaL_dostring(L,
        "local x=2.04541016 assert(x^2==x*x and math.pow(x,2)==x*x)")) {
        std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
        return 5;
    }
    Run(argc>1 ? unsigned(std::atoi(argv[1])) : 65536);
    lua_close(L);
}
