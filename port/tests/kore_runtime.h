#pragma once
#include "../src/moho/KoreLua.h"
#include "../src/moho/ScriptState.h"
#include <cstdio>
#include <cstdlib>
#include <string>
extern "C" {
#include <lua.h>
}
namespace korelua {
struct VM {
    Moho::ScriptState state;
    lua_State* L=state.Get();
    VM() {
        lua_pushnumber(L,3);
        Moho::Kore::RegisterSerialization(L);
        Moho::Kore::RegisterSerialization(L);
        if (lua_gettop(L)!=1 || lua_tonumber(L,1)!=3) std::abort();
        lua_pop(L,1);
        Run(R"lua(
            assert(not pcall(serialize.fromstring,'bad'))
            assert(not pcall(serialize.tostring,math.abs))
            assert(not pcall(serialize.fromstring,
                '{ -1 "KoreObject" 0 5 N -1 "SmallTable" 0 0 4294967295 2147483648 0 { 0 0 } } } { 0 0 }'))
        )lua");
    }
    void Run(const std::string& text) {
        if (!state.Run(text,"@fixture") && !lua_gettop(L)) return;
        std::fprintf(stderr,"Lua: %s\n",lua_tostring(L,-1));
        std::abort();
    }
    std::string Result(unsigned i) {
        lua_getglobal(L,"probe");
        auto id=std::to_string(i);
        lua_pushlstring(L,id.data(),id.size());
        if (lua_pcall(L,1,1,0) || lua_gettop(L)!=1) {
            std::fprintf(stderr,"Lua test %u: %s\n",i,lua_tostring(L,-1));
            std::abort();
        }
        std::string value(lua_tostring(L,-1));
        lua_pop(L,1);
        return value;
    }
};
} // namespace korelua
