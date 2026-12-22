#include "STIMap.h"
#include "DoScript.h"
#include "LuaObject.h"
extern "C" {
#include <lua.h>
}

namespace Moho {

const LuaObject* STIMap::TerrainDefinition(std::uint8_t type) const {
    return type<mTypes.size() ? &mTypes[type] : nullptr;
}

void STIMap::ReleaseTerrainTypes(lua_State* state) {
    // LuaPlus invalidates references when a root closes. Release the native
    // registry slots while the root is live, including shared terrain views.
    if (state) for (auto& type:mTypes)
        if (type.State()==state) type.Release();
}

bool STIMap::LoadTerrainTypes(lua_State* L) {
    struct Restore {
        lua_State* state;
        int top;
        ~Restore() { lua_settop(state,top); }
    } restore{L,lua_gettop(L)};
    lua_newtable(L);
    LuaReference env(L,-1);
    if (!DoScript(L,"/lua/common/TerrainTypes.lua",&env)) return false;

    lua_getfield(L,-1,"TerrainTypes");
    std::vector<LuaObject> entries;
    if (lua_istable(L,-1)) {
        lua_pushnil(L);
        while (lua_next(L,-2)) {
            if (lua_istable(L,-1)) {
                lua_getfield(L,-1,"TypeCode");
                if (!lua_isnil(L,-1)) entries.emplace_back(L,-2);
                lua_pop(L,1);
            }
            lua_pop(L,1);
        }
    }
    // Resize preserves prior records on a reload. Each type code occupies
    // the low byte, including when it came from a numeric string.
    lua_pushnil(L);
    mTypes.resize(256,LuaObject(L,-1));
    lua_pop(L,1);
    for (const auto& entry:entries) {
        entry.PushArgument(L);
        lua_getfield(L,-1,"TypeCode");
        auto type=std::uint8_t(LuaArgument(L,-1).ToInteger());
        lua_pop(L,1);
        mTypes[type]=entry;
        lua_getfield(L,-1,"Blocking");
        if (lua_toboolean(L,-1)) mBlocking[type]=true;
        lua_pop(L,2);
    }
    return true;
}

} // namespace Moho
