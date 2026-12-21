#pragma once
#include "LuaBinder.h"
#include <array>
#include <memory>
#include <vector>

namespace Moho {
class AiNavigatorLuaBindings {
public:
    explicit AiNavigatorLuaBindings(LuaInitGroups&);
    static const std::array<LuaBinding,12> entries;
private:
    std::vector<std::unique_ptr<CScrLuaInitForm>> mForms;
};
} // namespace Moho
