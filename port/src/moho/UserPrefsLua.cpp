#include "UserPrefsLua.h"
#include "LuaTable.h"
#include "LuaTransfer.h"
extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

namespace Moho {
namespace {
UserPrefsLua& Host(lua_State* L) {
    return *static_cast<UserPrefsLua*>(LuaBindingContext(L));
}
int GetOptions(lua_State* L) {                                                 // 0xacad90
    auto key=luaL_checkstring(L,1);
    auto object=LuaCopyObject(Host(L).preferences.Option(key),L);
    if (!object.Push()) lua_pushnil(L);
    return 1;
}
int GetAntiAliasingOptions(lua_State* L) {                                     // 0xacaf50
    auto& modes=Host(L).modes;
    lua_createtable(L,int(modes.size()+1),0);
    lua_pushnumber(L,0);
    lua_rawseti(L,-2,1);
    int i=2;
    for (auto mode:modes) {
        lua_pushnumber(L,float(int((mode.type<<5)|mode.quality)));
        lua_rawseti(L,-2,i++);
    }
    return 1;
}
int GetPreference(lua_State* L) {                                              // 0xacb130
    lua_settop(L,2);
    auto key=luaL_checkstring(L,1);
    auto value=LuaCopyObject(Host(L).preferences.Read(key),L);
    // Returning the argument itself retains the identity of a default table.
    if (!LuaIsNil(value) && !value.Push()) lua_pushnil(L);
    return 1;
}
int SetPreference(lua_State* L) {                                              // 0xacb3a0
    auto key=luaL_checkstring(L,1);
    lua_settop(L,2);
    Host(L).preferences.WriteObject(key,LuaObject(L,2));
    return 0;
}
int SavePreferences(lua_State* L) {                                            // 0xacb520
    Host(L).preferences.RequestSave();
    return 0;
}
int HaveRoomToSavePreferences(lua_State* L) {                                  // 0xacb5a0
    lua_pushboolean(L,1);
    return 1;
}
int GetStorageDevice(lua_State* L) {                                           // 0xacb650
    lua_pushnumber(L,1);
    return 1;
}
} // namespace

const LuaBinding UserPrefsLua::bindings[7]={
    {"GetOptions","obj GetOptions()",GetOptions},
    {"GetAntiAliasingOptions","obj GetAntiAliasingOptions()",GetAntiAliasingOptions},
    {"GetPreference","obj GetPreference(string, [default])",GetPreference},
    {"SetPreference","SetPreference(string, obj)",SetPreference},
    {"SavePreferences","SavePreferences()",SavePreferences},
    {"HaveRoomToSavePreferences","HaveRoomToSavePreferences()",HaveRoomToSavePreferences},
    {"GetStorageDevice","GetStorageDevice - returns the storage device current in use(0=none, 1=HDD, >1 MU)",GetStorageDevice}
};
UserPreferenceBindings::UserPreferenceBindings(LuaInitGroups& groups,UserPrefsLua& host) {
    for (std::size_t i=0;i<forms.size();++i)
        forms[i].emplace(groups.user,UserPrefsLua::bindings[i],"<global>",nullptr,&host);
}
void UserPrefsLua::Register(lua_State* L) { RegisterLuaBindings(L,bindings,7,this); }
} // namespace Moho
