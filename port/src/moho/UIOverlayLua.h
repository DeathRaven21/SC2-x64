#pragma once
#include "LuaBinder.h"

namespace Moho {
struct RangeOverlaySession;
class UserOrderContext;

struct UIOverlayContext {
    UserOrderContext& orders;
    RangeOverlaySession& filters;
};
void RegisterUIOverlayLua(lua_State*,UIOverlayContext&);
struct UIOverlayBindings {
    UIOverlayBindings(LuaInitGroups&,UIOverlayContext&);
private:
    CScrLuaBinder mMilitary,mIntel,mEconomy,mTeam,mLookup,mRetail;
};
} // namespace Moho
