#pragma once
#include "LuaBinder.h"

namespace Moho {
// The user Lua root owns FrontEndData. Other script states copy values
// across the boundary and never retain handles into the owner's stack.
struct FrontEndBindings {
    FrontEndBindings(LuaInitGroups&,lua_State* owner);
private:
    CScrLuaBinder mSet,mGet;
};
void RegisterFrontEndData(lua_State* caller,lua_State* owner);
} // namespace Moho