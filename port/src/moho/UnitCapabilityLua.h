#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class UnitCapabilityBindings {
public:
    explicit UnitCapabilityBindings(LuaInitGroups&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
