#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class UnitQueueBindings {
public:
    explicit UnitQueueBindings(LuaInitGroups&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
