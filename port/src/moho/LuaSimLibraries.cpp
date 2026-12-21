#include "LuaSimLibraries.h"
#include "KoreLua.h"
#include <cstring>
#include <new>
extern "C" {
#include <lua.h>
#include <lauxlib.h>
#include <lstate.h>
}

namespace Moho {
namespace {
char optionsKey;

int Tick(lua_State* L) {                                                      // 0xee6600
    SimOptions(L).ResetProfile();
    return 0;
}

int Optimizer(lua_State* L) {                                                 // 0xee5670
    const char* mode=luaL_optstring(L,-2,nullptr);
    if (!mode) return luaL_error(L,"Please specify whether to enable/disable a specific optimization.");
    static const char* const choices[]={"getfield","cse",nullptr};
    const unsigned mask=1u<<luaL_checkoption(L,-1,nullptr,choices);
    auto& flags=G(L)->sc2optimizer;
    if (std::strcmp(mode,"enable")==0) flags|=mask;
    else flags&=~mask;
    return 0;
}

const luaL_Reg profile[]={{"tick",Tick},{nullptr,nullptr}};
const luaL_Reg kore[]={{"optimizer",Optimizer},{nullptr,nullptr}};

// saveload.lua indexes these library and stream objects by identity.
// Preserve an existing host table and never open a process stream, an OS
// library or a native module loader in a data VM.
void NamedTable(lua_State* L,const char* name) {
    lua_getglobal(L,name);
    if (lua_istable(L,-1)) return;
    lua_pop(L,1);
    lua_newtable(L);
    lua_pushvalue(L,-1);
    lua_setglobal(L,name);
}
void Stream(lua_State* L,const char* key) {
    lua_getfield(L,-1,key);
    if (!lua_isnil(L,-1)) { lua_pop(L,1); return; }
    lua_pop(L,1);
    lua_newuserdata(L,1);
    lua_setfield(L,-2,key);
}
} // namespace

void LuaSimOptions::ResetProfile() {                                           // 0xed8660
    ticks138=ticks148=0;
    flag140=false;
}

LuaSimOptions& SimOptions(lua_State* L) {
    lua_pushlightuserdata(L,&optionsKey);
    lua_rawget(L,LUA_REGISTRYINDEX);
    auto* options=static_cast<LuaSimOptions*>(lua_touserdata(L,-1));
    lua_pop(L,1);
    if (!options) {
        lua_pushlightuserdata(L,&optionsKey);
        options=new(lua_newuserdata(L,sizeof(LuaSimOptions))) LuaSimOptions();
        lua_rawset(L,LUA_REGISTRYINDEX);
    }
    return *options;
}

unsigned LuaOptimizerFlags(lua_State* L) { return G(L)->sc2optimizer; }

void RegisterSimLibraries(lua_State* L) {
    int top=lua_gettop(L);
    Kore::RegisterSerialization(L);
    luaL_register(L,"profile",profile);                                        // 0xee65d0
    luaL_register(L,"kore",kore);                                              // 0xee5640
    NamedTable(L,"os");
    NamedTable(L,"package");
    NamedTable(L,"io");
    Stream(L,"stdin");
    Stream(L,"stdout");
    Stream(L,"stderr");
    lua_settop(L,top);
}
} // namespace Moho
