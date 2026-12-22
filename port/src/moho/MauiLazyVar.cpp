#include "MauiLazyVar.h"
#include "LuaUtility.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
struct RestoreTop {
    lua_State* state;
    int saved;
    explicit RestoreTop(lua_State* L) : state(L),saved(lua_gettop(L)) {}
    ~RestoreTop() { lua_settop(state,saved); }
};

int Write(lua_State* L) {
    lua_getfield(L,1,"SetValue");
    lua_pushvalue(L,1);
    lua_pushvalue(L,2);
    lua_call(L,2,0);
    return 0;
}
} // namespace

MauiLazyVar::MauiLazyVar(lua_State* L) {
    if (!L) return;
    RestoreTop restore(L);
    auto module=LuaImport(L,"/lua/system/lazyvar.lua");
    if (!module.Push() || !lua_istable(L,-1)) return;
    lua_getfield(L,-1,"Create");
    lua_pushnumber(L,0);
    if (!lua_pcall(L,1,1,0)) mValue=LuaObject(L,-1);
}

float MauiLazyVar::Get() const {
    auto* L=mValue.State();
    if (!L) return 0;
    RestoreTop restore(L);
    if (!mValue.Push() || !lua_istable(L,-1)) return 0;
    // The cache check bypasses __index. Only a nil value triggers evaluation.
    lua_rawgeti(L,-1,1);
    if (lua_isnil(L,-1)) {
        lua_pop(L,1);
        if (lua_pcall(L,0,1,0)) return 0;
    }
    return lua_type(L,-1)==LUA_TNUMBER ? float(lua_tonumber(L,-1)):0;
}

void MauiLazyVar::Set(float value) const {
    auto* L=mValue.State();
    if (!L) return;
    RestoreTop restore(L);
    lua_pushcfunction(L,Write);
    if (!mValue.Push()) return;
    lua_pushnumber(L,value);
    lua_pcall(L,2,0,0);
}
} // namespace Moho
