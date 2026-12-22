#pragma once
#include "LuaBinder.h"

namespace Moho {
class UserOrderContext;

void RegisterUISessionLua(lua_State*,UserOrderContext&);
struct UISessionBindings {
    UISessionBindings(LuaInitGroups&,UserOrderContext&);
private:
    CScrLuaBinder mRate,mArmies,mScore,mDelete;
};
} // namespace Moho
