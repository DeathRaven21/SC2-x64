#pragma once
#include "LuaBinder.h"

namespace Moho {
class UserOrderContext;

void RegisterUIFocusLua(lua_State*,UserOrderContext&);
struct UIFocusBindings {
    UIFocusBindings(LuaInitGroups&,UserOrderContext&);
private:
    CScrLuaBinder mPointer,mSet,mGet,mObserver;
};
} // namespace Moho
