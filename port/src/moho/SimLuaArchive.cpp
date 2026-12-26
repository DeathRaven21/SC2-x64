#include "SimLuaArchive.h"
#include "ArchiveFields.h"
#include "LuaTable.h"
#include "LuaFactory.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
LuaObject SimGlobals(lua_State* L) { return LuaObject(L,LUA_GLOBALSINDEX); }

void WriteScriptPairs(gpg::WriteArchive& archive,const LuaObject& table) {
    if (!LuaIsTable(table)) throw LuaRuntimeError("expected a table for script pairs");
    auto* L=table.State();
    table.Push();
    const bool globals=lua_rawequal(L,-1,LUA_GLOBALSINDEX);
    lua_pop(L,1);
    for (LuaTableIterator it(table);it;++it) {
        auto key=it.Key();
        auto value=it.Value();
        if (globals && key.Type()==LUA_TSTRING) {
            key.Push();
            lua_pushliteral(L,"__factory_objects");
            const bool cache=lua_rawequal(L,-1,-2);
            lua_pop(L,2);
            if (cache) value=LuaFactory::SaveCache(value);
        }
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
