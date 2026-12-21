#include "KoreLuaInternal.h"

namespace Moho::Kore {
using detail::Bridge;

int SerializeToString(lua_State* L) {
    // Collect eagerly as in 0x4dd08d. The native collector ends a full
    // collection in its pause state. It uses 0 where LuaPlus uses 6.
    unsigned long stats[6]{};
    for (unsigned i=0;;++i) {
        lua_gcinfo(L,stats);
        if (i>=2+(stats[0]!=0u ? 1u : 0u)) break;
        lua_gc(L,LUA_GCCOLLECT,1);
    }
    try {
        Bridge b(L);
        int top=lua_gettop(L);
        for (int i=1;i<=top && !lua_isnil(L,i);++i) b.state.stack.push_back(b.Capture(i,0));
        auto text=ToString(b.state);
        lua_pushlstring(L,text.data(),text.size());
        return 1;
    } catch (const std::exception& error) {
        lua_pushstring(L,error.what());
    }
    return lua_error(L);
}

int SerializeFromString(lua_State* L) {
    size_t length=0;
    const char* bytes=luaL_checklstring(L,1,&length);
    try {
        Bridge b(L);
        FromString(b.state,std::string(bytes,length));
        lua_settop(L,0);
        for (auto& item:b.state.stack) b.Push(item,0);
        return lua_gettop(L);
    } catch (const std::exception& error) {
        lua_pushstring(L,error.what());
    }
    return lua_error(L);
}

int OpenSerialization(lua_State* L) {
    static const luaL_Reg functions[]={
        {"tostring",SerializeToString},{"fromstring",SerializeFromString},{nullptr,nullptr}
    };
    luaL_register(L,"serialize",functions);
    lua_settop(L,0);
    return 0;
}
void RegisterSerialization(lua_State* L) {
    lua_pushcfunction(L,OpenSerialization);
    lua_call(L,0,0);
}
} // namespace Moho::Kore
