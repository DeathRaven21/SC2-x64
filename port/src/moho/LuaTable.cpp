#include "LuaTable.h"
#include <cstdio>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
[[noreturn]] void TableError(lua_State* state,const char* message) {             // 0xedb110
    if (state) {
        int top=lua_gettop(state);
        lua_getglobal(state,"debug");
        if (lua_istable(state,-1)) {
            lua_getfield(state,-1,"traceback");
            if (lua_isfunction(state,-1)) {
                lua_pushstring(state,message);
                lua_pushnumber(state,2);
                if (!lua_pcall(state,2,1,0)) {
                    if (auto* text=lua_tostring(state,-1)) {
                        std::printf("%s\n",text);
                        LuaRuntimeError error(text);
                        lua_settop(state,top);
                        throw error;
                    }
                }
            }
        }
        lua_settop(state,top);
    }
    throw LuaRuntimeError(message);
}

int AssignValue(lua_State* L) {                                                    // 0xeccfe0
    // LuaPlus bypasses __newindex for host bindings.
    lua_rawset(L,1);
    return 0;
}

void FinishAssign(lua_State* L,int top) {
    if (lua_pcall(L,3,0,0)) {
        auto* error=lua_tostring(L,-1);
        LuaRuntimeError message(error ? error:"script pair assignment failed");
        lua_settop(L,top);
        throw message;
    }
}

bool IsType(const LuaObject& object,int type) {
    if (!object.Push()) return false;
    auto* state=object.State();
    const bool result=lua_type(state,-1)==type;
    lua_pop(state,1);
    return result;
}
} // namespace

bool LuaIsNil(const LuaObject& object) { return IsType(object,LUA_TNIL); }
bool LuaIsTable(const LuaObject& object) { return IsType(object,LUA_TTABLE); }

LuaObject LuaNil(lua_State* state) {
    return LuaObject(state,0); // index zero constructs a referenced nil
}

LuaObject LuaRawField(const LuaObject& table,const char* name) {
    auto* state=table.State();
    if (!table.Push()) return {};
    if (!lua_istable(state,-1)) {
        lua_pop(state,1);
        return {};
    }
    lua_pushstring(state,name);
    lua_rawget(state,-2); // 0x518180 bypasses __index
    LuaObject field(state,-1);
    lua_pop(state,2);
    return field;
}

LuaObject LuaRawField(const LuaObject& table,const LuaObject& key) {
    if (!LuaIsTable(table)) TableError(table.State(),"Attempt to index non-table value: \n");
    auto* state=table.State();
    if (key.State()!=state) throw LuaRuntimeError("invalid script pair state");
    table.Push();
    key.Push();
    lua_rawget(state,-2);
    LuaObject field(state,-1);
    lua_pop(state,2);
    return field;
}

void LuaRawAssign(const LuaObject& table,const char* key,const LuaObject& value) {
    auto* L=table.State();
    if (!LuaIsTable(table)) TableError(L,"Attempt to set an object in a non-table value: \n");
    const int top=lua_gettop(L);
    lua_pushcfunction(L,AssignValue);
    table.Push();
    lua_pushstring(L,key);
    // A detached LuaPlus object represents nil. A live value may come
    // from another coroutine of this VM. String keys bypass __newindex.
    if (!value.State()) lua_pushnil(L);
    else if (!value.PushArgument(L).State()) {
        lua_settop(L,top);
        throw LuaRuntimeError("invalid script field state");
    }
    FinishAssign(L,top);
}

void LuaRawAssignBool(const LuaObject& table,const char* key,bool value) {
    auto* L=table.State();
    if (!LuaIsTable(table)) TableError(L,"Attempt to set a boolean in a non-table value: \n");
    const int top=lua_gettop(L);
    lua_pushcfunction(L,AssignValue);
    table.Push();
    lua_pushstring(L,key);
    lua_pushboolean(L,value);
    FinishAssign(L,top);
}

void LuaRawAssign(const LuaObject& table,const LuaObject& key,const LuaObject& value) {
    auto* L=table.State();
    if (!LuaIsTable(table)) TableError(table.State(),"Attempt to set an object in a non-table value: \n");
    const int top=lua_gettop(L);
    if (key.State()!=L || value.State()!=L) throw LuaRuntimeError("invalid script pair state");
    lua_pushcfunction(L,AssignValue);
    table.Push();
    key.Push();
    value.Push();
    FinishAssign(L,top);
}

unsigned LuaTableCount(const LuaObject& table) {
    // Named entries in the frontend's tip list count too.
    unsigned count=0;
    for (LuaTableIterator it(table);it;++it) ++count;
    return count;
}

LuaTableIterator::LuaTableIterator(const LuaObject& table)
    : mTable(table),mValue(LuaNil(table.State())) {
    Reset();
}

void LuaTableIterator::Reset() {
    mKey=LuaNil(mTable.State());
    ++*this;
}

LuaTableIterator& LuaTableIterator::operator++() {
    mValid=false;
    auto* state=mTable.State();
    if (!mTable.Push()) return *this;
    if (lua_istable(state,-1) && mKey.Push() && lua_next(state,-2)) {
        mKey=LuaObject(state,-2);
        mValue=LuaObject(state,-1);
        lua_pop(state,2);
        mValid=true;
    }
    lua_pop(state,1);
    return *this;
}

} // namespace Moho
