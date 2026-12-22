#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class PlatoonFormationLuaBindings {
public:
    explicit PlatoonFormationLuaBindings(LuaInitGroups&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
