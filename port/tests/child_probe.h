#pragma once
#include "gpg/LuaChunk.h"
#include <cstdlib>
extern "C" {
#include <lua.h>
}

namespace childprobe {
inline void Run(lua_State* main,const char* script) {
    int top=lua_gettop(main);
    auto* child=lua_newthread(main);
    if (gpg::LoadLuaChunk(child,script,"@child") || lua_pcall(child,0,0,0) ||
        lua_gettop(child) || lua_gettop(main)!=top+1 || lua_tothread(main,-1)!=child) std::abort();
    lua_pop(main,1);
}
} // namespace childprobe
