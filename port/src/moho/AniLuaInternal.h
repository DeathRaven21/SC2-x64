#pragma once
#include "ScriptObjectCast.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ani_lua {
template<class T> T* Require(lua_State* L,bool allowDestroyed=false) {
    return RequireScriptObject<T>(L,1,allowDestroyed);
}

template<int (*fn)(lua_State*)> int Invoke(lua_State* L) {
    try { return fn(L); }
    catch (const std::exception& e) { lua_pushstring(L,e.what()); }
    return lua_error(L);
}
} // namespace Moho::ani_lua
