#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class UnitMovementBindings {
public:
    explicit UnitMovementBindings(LuaInitGroups&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
