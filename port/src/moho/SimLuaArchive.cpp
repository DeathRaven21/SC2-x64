#include "SimLuaArchive.h"
#include "ArchiveFields.h"
#include "LuaTable.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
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
        LuaRawAssign(table,key,value);
    }
}
} // namespace Moho
