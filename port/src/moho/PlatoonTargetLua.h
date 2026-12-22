#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class PlatoonTargetLuaBindings {
public:
    explicit PlatoonTargetLuaBindings(LuaInitGroups&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
