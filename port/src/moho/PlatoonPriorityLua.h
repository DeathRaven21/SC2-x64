#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class PlatoonPriorityLuaBindings {
public:
    explicit PlatoonPriorityLuaBindings(LuaInitGroups&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
