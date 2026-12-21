#pragma once
#include "LuaObject.h"

namespace Moho {

// Update an existing Lua value, retaining table identity and unrelated keys.
// The destination must already belong to the VM. The source is a finite
// reflected value tree, with valid object storage for each non-null slot.
void REF_ToLua(const gpg::RRef& source,LuaObject& destination);                 // 0x503e00
LuaObject REF_ToLua(const gpg::RRef& source,lua_State*);                        // 0x5041b0

// Assignments before and after a field error survive a false result.
// Recursive field and array reads allow unknown fields in nested records.
bool REF_FromLua(const LuaObject& source,const gpg::RRef& destination,
                 bool ignoreUnknown=false);                                   // 0x504220

} // namespace Moho
