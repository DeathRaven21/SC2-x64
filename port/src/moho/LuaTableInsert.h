#pragma once
#include "LuaObject.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
// The destination table is at the top of L and remains there. A zero index
// selects the two-argument call. The original looks up the current global
// table.insert for each value, so scripts may change it between calls.
inline void LuaTableInsert(lua_State* L,const LuaObject& object,int index=0) { // 0xecbf10, 0xecbfb0
    auto invoke=[](lua_State* state) -> int {
        int n=lua_gettop(state);
        lua_getglobal(state,"table");
        lua_getfield(state,-1,"insert");
        for (int i=1;i<=n;++i) lua_pushvalue(state,i);
        lua_call(state,n,0);
        return 0;
    };
    lua_pushcfunction(L,invoke);
    lua_pushvalue(L,-2);
    if (index) lua_pushinteger(L,index);
    if (!object.PushArgument(L).State()) lua_pushnil(L);
    // Keep lookup and invocation inside pcall to release native temporaries
    // before a Lua error returns to the VM.
    if (lua_pcall(L,index ? 3:2,0,0)) {                                       // 0x639a30
        const char* text=lua_tostring(L,-1);
        LuaRuntimeError error(text ? text:"table.insert failed");
        lua_pop(L,1);
        throw error;
    }
}
} // namespace Moho
