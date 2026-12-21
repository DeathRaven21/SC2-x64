#pragma once
#include "LuaBinder.h"
#include <array>
#include <memory>
#include <vector>

namespace Moho {
class AimLuaBindings {
public:
    explicit AimLuaBindings(LuaInitGroups&);
    static const std::array<LuaBinding,10> entries;
private:
    std::vector<std::unique_ptr<CScrLuaInitForm>> mForms;
};
} // namespace Moho
