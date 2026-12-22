#include "FrontEndData.h"
#include "LuaTable.h"
#include "LuaTransfer.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
lua_State* Owner(lua_State* L) {
    auto* owner=static_cast<lua_State*>(LuaBindingContext(L));
    return owner?owner:L;
}

int SetFrontEndData(lua_State* L) {                                            // 0xa453e0
    try {
        auto* owner=Owner(L);
        auto table=LuaRawField(LuaObject(owner,LUA_GLOBALSINDEX),"FrontEndData");
        auto value=LuaCopyObject(LuaObject(L,2),owner);
        auto key=LuaCopyObject(LuaObject(L,1),owner);
        LuaRawAssign(table,key,value);
        return 0;
    } catch (const LuaRuntimeError& e) {
        lua_pushstring(L,e.what());
    }
    return lua_error(L);
}

int GetFrontEndData(lua_State* L) {                                            // 0xa456f0
    try {
        auto* owner=Owner(L);
        auto table=LuaRawField(LuaObject(owner,LUA_GLOBALSINDEX),"FrontEndData");
        auto key=LuaCopyObject(LuaObject(L,1),owner);
        auto result=LuaCopyObject(LuaRawField(table,key),L);
        if (!result.PushArgument(L).IsPresent()) lua_pushnil(L);
        return 1;
    } catch (const LuaRuntimeError& e) {
        lua_pushstring(L,e.what());
    }
    return lua_error(L);
}

const LuaBinding bindings[]={
    {"SetFrontEndData","SetFrontEndData(key, data)",SetFrontEndData},
    {"GetFrontEndData","table GetFrontEndData(key)",GetFrontEndData}
};
} // namespace

FrontEndBindings::FrontEndBindings(LuaInitGroups& groups,lua_State* owner)
    : mSet(groups.user,bindings[0],"<global>",nullptr,owner),
      mGet(groups.user,bindings[1],"<global>",nullptr,owner) {}

void RegisterFrontEndData(lua_State* L,lua_State* owner) {
    RegisterLuaBindings(L,bindings,2,owner);
}
} // namespace Moho