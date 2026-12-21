#pragma once
#include "Unit.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
// Unlike Unit::Require, a missing holder, an expired object and a different
// reflected class all produce a null unit. The Lua reference stays rooted.
inline Unit* FindScriptUnit(const LuaObject& value) {                        // 0x7d8d00
    auto* L=value.State();
    if (!L || !value.Push()) return nullptr;
    auto* object=CScriptObject::Find(L,-1);
    lua_pop(L,1);
    return object ? Unit::FromRef(gpg::REF_MakeDynamic(object)):nullptr;
}
} // namespace Moho
