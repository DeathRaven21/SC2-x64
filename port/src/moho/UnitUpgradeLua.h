#pragma once
#include "LuaBinder.h"

namespace Moho {
class UnitUpgradeBindings {
public:
    explicit UnitUpgradeBindings(LuaInitGroups&);
private:
    CScrLuaBinder mNotify;
};
} // namespace Moho
