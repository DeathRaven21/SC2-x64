#pragma once
#include "LuaDiagnostic.h"
#include "LuaTableInsert.h"
#include "PlatoonOrders.h"

namespace Moho::platoon_lua {
inline ESquadClass OptionalSquad(lua_State* L,int index) {
    if (lua_gettop(L)<index) return AllAssignedSquads;
    auto* text=LuaArgument(L,index).ToString();
    if (!text) throw LuaRuntimeError("Expected a squad class");
    ESquadClass kind{};
    LuaSetEnum(L,gpg::REF_MakeDynamic(&kind),text);
    return kind;
}

inline int PushCommands(lua_State* L,const CUnitCommandList& commands) {
    lua_newtable(L);
    for (auto& ref:commands)
        if (auto* command=ref.Get()) LuaTableInsert(L,command->Table());
    return 1;
}
} // namespace Moho::platoon_lua
