#pragma once
#include "IUnit.h"
#include "LuaBindings.h"
#include "LuaObject.h"
#include "StatValues.h"
extern "C" {
#include <lua.h>
}

namespace Moho::unit_stat_lua {
inline const char* StatName(lua_State* L) {
    auto* name=LuaArgument(L,2).ToString();
    if (!name) throw LuaRuntimeError("Expected a unit statistic name");
    return name;
}

inline int GetStat(lua_State* L,const IUnit& unit) {                          // 0x7cee60, 0xaba9f0
    auto* name=StatName(L);
    LuaArgument initial(L,3);
    StatItem* item=nullptr;
    if (!initial.IsPresent() || initial.IsNil()) item=unit.FindStat(name);
    // The two numeric tag checks in the original are identical. The typed
    // accessor chooses the kind on creation and discards the default value.
    else if (initial.IsNumber()) item=unit.GetStat(name);
    else if (initial.Type()==LUA_TSTRING) item=unit.GetStringStat(name);
    if (!item) lua_pushnil(L);
    else if (!PushStatTable(L,*item)) throw LuaRuntimeError("Failed to build unit statistic table");
    return 1;
}

} // namespace Moho::unit_stat_lua
