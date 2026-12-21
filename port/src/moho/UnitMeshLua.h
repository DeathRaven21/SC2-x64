#pragma once
#include "LuaBinder.h"

namespace Moho {
struct ResourceFactoryHost;

class UnitMeshLuaBindings {
public:
    explicit UnitMeshLuaBindings(LuaInitGroups&,ResourceFactoryHost* =nullptr);
private:
    CScrLuaBinder mUnderlay,mPrefetch;
};
} // namespace Moho
