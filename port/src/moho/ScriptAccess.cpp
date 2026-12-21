#include "ScriptAccess.h"
extern "C" {
#include <lua.h>
}

namespace Moho {

const char* ScriptTypeName(const gpg::RRef& ref) {
    return ref.mType ? ref.mType->GetName() : "null";
}

unsigned ScriptFieldCount(const gpg::RRef& ref) {
    return ref.mType ? unsigned(ref.mType->mFields.size()) : 0;
}

bool LuaStringCompatible(const LuaObject& obj) {
    if (!obj.Push()) return false;
    auto* state=obj.State();
    bool result=lua_isstring(state,-1);
    lua_pop(state,1);
    return result;
}

bool LuaStringCompatible(lua_State* state,int index) {
    return LuaArgument(state,index).IsPresent() && lua_isstring(state,index);
}

void LuaSetEnvironment(lua_State* state,int index) {
    if (!state || !lua_gettop(state)) return;
    if (LuaArgument(state,index).IsPresent()) {
        // The LuaPlus VM explicitly rejects userdata here at 0xecb17f.
        if (lua_type(state,index)==LUA_TUSERDATA) {
            lua_pushliteral(state,"Setting of userdata environments is disabled.");
            lua_error(state);
        }
        if (lua_istable(state,-1)) {
            lua_setfenv(state,index);
            return;
        }
    }
    lua_pop(state,1);
}
} // namespace Moho
