#include "UserUnitLua.h"
#include "UserUnit.h"
#include "AniLuaInternal.h"
#include "LuaTable.h"
#include "LuaUtility.h"

namespace Moho {

void UserUnit::AddSelectionSet(const char* name) { mSelectionSets.emplace(name); }
void UserUnit::RemoveSelectionSet(const char* name) { mSelectionSets.erase(name); }
bool UserUnit::HasSelectionSet(const char* name) const { return mSelectionSets.count(name)!=0; }

void UserUnit::InheritSelectionSets(const UserUnit* source,lua_State* L) {
    if (!source) return;
    // A callback can alter the source set. The original visits a sorted copy.
    const auto names=source->mSelectionSets;                                   // 0xa7a690
    LuaObject add;
    if (L) {
        auto module=LuaImport(L,"/lua/ui/game/selection.lua");
        if (module.Push()) {
            add=LuaRawField(LuaObject(L,-1),"AddUnitToSelectionSet");
            lua_pop(L,1);
        }
    }
    for (const auto& name:names) {
        AddSelectionSet(name.c_str());
        if (add.Push()) {
            lua_pushlstring(L,name.data(),name.size());
            if (!Table().PushArgument(L).State()) lua_pushnil(L);
            if (lua_pcall(L,2,0,0)) {                                        // 0xabe360
                const char* text=lua_tostring(L,-1);
                LuaRuntimeError error(text ? text:"AddUnitToSelectionSet failed");
                lua_pop(L,1);
                throw error;
            }
        }
    }
}

LuaMetatableFactory& UserUnitMethods() {
    static LuaMetatableFactory factory;
    return factory;
}

namespace {
const char* Name(lua_State* L) {
    const char* name=LuaArgument(L,2).ToString();
    if (!name) throw LuaRuntimeError("Expected a selection set name");
    return name;
}

int Add(lua_State* L) {                                                       // 0xabb2c0
    if (auto* unit=RequireScriptObject<UserUnit>(L,1,true)) unit->AddSelectionSet(Name(L));
    return 0;
}
int Remove(lua_State* L) {                                                    // 0xabb410
    if (auto* unit=RequireScriptObject<UserUnit>(L,1,true)) unit->RemoveSelectionSet(Name(L));
    return 0;
}
int Has(lua_State* L) {                                                       // 0xabb560
    auto* unit=RequireScriptObject<UserUnit>(L,1,true);
    if (unit) lua_pushboolean(L,unit->HasSelectionSet(Name(L)));
    else lua_pushnil(L);
    return 1;
}
int List(lua_State* L) {                                                      // 0xabb6e0
    auto* unit=RequireScriptObject<UserUnit>(L,1);
    lua_createtable(L,int(unit->mSelectionSets.size()),0);
    int i=0;
    for (const auto& name:unit->mSelectionSets) {
        lua_pushlstring(L,name.data(),name.size());
        lua_rawseti(L,-2,++i);
    }
    return 1;
}

const LuaBinding methods[]={
    {"AddSelectionSet","AddSelectionSet(string) -- add a selection set name to a unit",ani_lua::Invoke<Add>},
    {"RemoveSelectionSet","RemoveSelectionSet(string) -- remove a selection set name from a unit",ani_lua::Invoke<Remove>},
    {"HasSelectionSet","bool HasSelectionSet(string) -- see if a unit belongs to a given selection set",ani_lua::Invoke<Has>},
    {"GetSelectionSets","table GetSelectionSets() -- get table of all selection sets unit belongs to",ani_lua::Invoke<List>},
};
} // namespace

UserUnitLuaBindings::UserUnitLuaBindings(LuaInitGroups& groups) {
    UserUnit::RegisterReflection();
    for (const auto& f:methods)
        mForms.push_back(std::make_unique<CScrLuaBinder>(groups.user,f,"UserUnit",&UserUnitMethods()));
}

} // namespace Moho
