#pragma once
#include "LuaBinder.h"

namespace Moho {
class WarpLuaBindings {
public:
    explicit WarpLuaBindings(LuaInitGroups&);
private:
    CScrLuaBinder mWarp;
};
} // namespace Moho
