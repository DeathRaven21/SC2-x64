#pragma once
#include "LuaBinder.h"

namespace Moho {
class UnitTransportBindings {
public:
    explicit UnitTransportBindings(LuaInitGroups&);
private:
    CScrLuaBinder mDetach;
};
} // namespace Moho