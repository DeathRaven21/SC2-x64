#pragma once
#include "Entity.h"
#include "EntityScript.h"
#include "LuaCallObserver.h"
#include <optional>
extern "C" {
#include <lua.h>
}

namespace Moho {
// 0x75ff50. Attached scripts see the old death flags during notification.
inline bool MarkKilled(Entity& entity) {
    ScopedWeakPtr<Entity> alive(&entity);
    if (auto* parent=entity.mParent.Get()) CallEntityMethod(*parent,"OnAttachedKilled",&entity);
    if (!alive.Get()) return false;
    // A script can detach an entry during this notification. Keep the
    // original order and skip any remaining entities that have expired.
    auto children=entity.mAttachedEntities;
    for (auto& child:children) {
        if (auto* e=child.Get()) CallEntityMethod(*e,"OnParentKilled",&entity);
        if (!alive.Get()) return false;
    }
    entity.mVariable.mUnknown116=true;
    entity.mVariable.mUnknown115=true;
    return true;
}

// Unit and prop callbacks receive self, an instigator table or nil, and
// a cause. A supplied overkill argument selects the four-argument call.
// The three-argument animation query consumes a string result.
inline std::optional<std::string> EntityKillMethod(Entity& object,const char* name,
        Entity* instigator,const char* reason,const float* overkill) {
    ScopedWeakPtr<Entity> alive(&object);
    auto method=object.Get(name);
    auto* L=method.State();
    if (!L || !alive.Get()) return {};
    int top=lua_gettop(L);
    std::optional<std::string> result;
    if (method.Push() && lua_toboolean(L,-1) && object.Table().Push()) {
        if (!instigator || !instigator->Table().PushArgument(L).State()) lua_pushnil(L);
        lua_pushstring(L,reason);
        if (overkill) lua_pushnumber(L,*overkill);
        if (!LuaCallback(L,overkill?4:3,overkill?0:1,name) && !overkill && lua_type(L,-1)==LUA_TSTRING)
            result=lua_tostring(L,-1);
    }
    lua_settop(L,top);
    return result;
}
} // namespace Moho
