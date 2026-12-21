#include "EntitySet.h"
#include "Entity.h"
#include "LuaTableInsert.h"
#include <algorithm>

namespace Moho {
void EntitySetBase::Prune() {
    auto* end=std::remove_if(mMembers.begin(),mMembers.end(),                 // 0x7827f0
        [](const Entity* e) { return e && e->mUnknown1A2; });
    mMembers.EraseRange(end,mMembers.end());
}

LuaObject EntitySetBase::ToLua(lua_State* state) const {
    struct Restore {
        lua_State* state;
        int top;
        ~Restore() { lua_settop(state,top); }
    } restore{state,lua_gettop(state)};
    lua_createtable(state,int(mMembers.size()),0);                            // 0xecbb90
    int index=1;
    for (const Entity* e:mMembers) {
        if (e) LuaTableInsert(state,e->Table(),index);                        // 0xecbfb0
        ++index;
    }
    return LuaObject(state,-1);
}
} // namespace Moho
