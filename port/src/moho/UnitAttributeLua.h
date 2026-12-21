#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class UnitAttributeBindings {
public:
    explicit UnitAttributeBindings(LuaInitGroups&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
