#include "SimLuaArchive.h"
#include "ArchiveFields.h"
#include "LuaTable.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
int AssignValue(lua_State* L) {                                                    // 0xeccfe0
    // LuaPlus bypasses __newindex while restoring host bindings.
    lua_rawset(L,1);
    return 0;
}

void Assign(const LuaObject& table,const LuaObject& key,const LuaObject& value) {
    auto* L=table.State();
    const int top=lua_gettop(L);
    if (key.State()!=L || value.State()!=L) throw LuaRuntimeError("invalid script pair state");
    lua_pushcfunction(L,AssignValue);
    table.Push();
    key.Push();
    value.Push();
    if (lua_pcall(L,3,0,0)) {
        auto* error=lua_tostring(L,-1);
        LuaRuntimeError message(error ? error:"script pair assignment failed");
        lua_settop(L,top);
        throw message;
    }
}
} // namespace

LuaObject SimGlobals(lua_State* L) { return LuaObject(L,LUA_GLOBALSINDEX); }

void WriteScriptPairs(gpg::WriteArchive& archive,const LuaObject& table) {
    if (!LuaIsTable(table)) throw LuaRuntimeError("expected a table for script pairs");
    for (LuaTableIterator it(table);it;++it) {
        auto key=it.Key();
        auto value=it.Value();
        archive_fields::Field(archive,key);
        archive_fields::Field(archive,value);
    }
    auto end=LuaNil(table.State());
    archive_fields::Field(archive,end);
}

void ReadScriptPairs(gpg::ReadArchive& archive,const LuaObject& table) {
    if (!LuaIsTable(table)) throw LuaRuntimeError("expected a table for script pairs");
    for (;;) {
        LuaObject key,value;
        archive_fields::Field(archive,key);
        if (LuaIsNil(key)) break;
        archive_fields::Field(archive,value);
        Assign(table,key,value);
    }
}
} // namespace Moho
