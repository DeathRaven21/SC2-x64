#pragma once
#include <memory>
#include <new>
#include <utility>
extern "C" {
#include <lua.h>
}

// Store one retained flag per VM, shared by the root and its coroutines.
// Only the atomic value crosses simulation and UI threads.
namespace Moho::ui {
template<class T> void BindFlag(lua_State* L,void* key,std::shared_ptr<T> flag) {
    lua_pushlightuserdata(L,key);
    if (flag) {
        using Owner=std::shared_ptr<T>;
        new(lua_newuserdata(L,sizeof(Owner))) Owner(std::move(flag));
        lua_newtable(L);
        lua_pushcfunction(L,[](lua_State* state) {
            static_cast<Owner*>(lua_touserdata(state,1))->~Owner();
            return 0;
        });
        lua_setfield(L,-2,"__gc");
        lua_setmetatable(L,-2);
    } else lua_pushnil(L);
    lua_rawset(L,LUA_REGISTRYINDEX);
}
template<class T> std::shared_ptr<T> ReadFlag(lua_State* L,void* key) {
    lua_pushlightuserdata(L,key);
    lua_rawget(L,LUA_REGISTRYINDEX);
    auto* flag=static_cast<const std::shared_ptr<T>*>(lua_touserdata(L,-1));
    std::shared_ptr<T> out;
    if (flag) out=*flag;
    lua_pop(L,1);
    return out;
}
} // namespace Moho::ui
