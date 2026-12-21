#include "ScriptState.h"
#include "gpg/Log.h"
#include "gpg/LuaChunk.h"
#include <new>
extern "C" {
#include <lualib.h>
}

namespace Moho {
namespace {
int ScriptLog(lua_State* state) {                                               // 0x46f990
    const int count=lua_gettop(state);
    if (!count) return luaL_argerror(state,1,"Argument expected to LS_LOG");
    luaL_checkstack(state,3,"LOG");
    lua_getglobal(state,"tostring");
    for (int i=1;i<=count;++i) {
        lua_pushvalue(state,-1);
        lua_pushvalue(state,i);
        lua_call(state,1,1);
        lua_replace(state,i);
    }
    lua_pop(state,1);
    lua_concat(state,count);
    if (auto* text=lua_tostring(state,-1)) gpg::LOG_Write(1,text);
    return 0;
}

void Open(lua_State* state,lua_CFunction function,const char* name) {
    lua_pushcfunction(state,function);
    lua_pushstring(state,name);
    lua_call(state,1,0);
}
} // namespace

ScriptState::ScriptState() : mState(luaL_newstate()) {
    if (!mState) throw std::bad_alloc();
    // Data scripts use a subset of the original LuaPlus library table. The
    // caller controls script bytes and any additional file or engine APIs.
    Open(mState,luaopen_base,"");
    for (const char* global:{"dofile","loadfile"}) {
        lua_pushnil(mState);
        lua_setglobal(mState,global);
    }
    Open(mState,luaopen_string,LUA_STRLIBNAME);
    Open(mState,luaopen_table,LUA_TABLIBNAME);
    Open(mState,luaopen_math,LUA_MATHLIBNAME);
    lua_register(mState,"LOG",ScriptLog);
    lua_register(mState,"_ALERT",ScriptLog);
}

ScriptState::~ScriptState() { lua_close(mState); }

int ScriptState::Run(std::string_view bytes,const char* path) {
    if (int error=gpg::LoadLuaChunk(mState,bytes,path)) return error;
    return lua_pcall(mState,0,0,0);
}

} // namespace Moho
