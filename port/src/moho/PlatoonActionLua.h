#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class PlatoonActionLuaBindings {
public:
    explicit PlatoonActionLuaBindings(LuaInitGroups&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
