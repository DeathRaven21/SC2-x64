#pragma once
#include "LuaBinder.h"

namespace Moho {
class UserOrderContext;
class SharedRandom;

// Clocks read the current player frame on every call. The optional stream
// is borrowed for the lifetime of the registered Lua closures.
class UserSessionLuaBindings {
public:
    UserSessionLuaBindings(LuaInitGroups&,UserOrderContext&,SharedRandom* random=nullptr);
private:
    CScrLuaBinder mCurrent,mTime,mTick,mRect,mRandom;
};
} // namespace Moho
