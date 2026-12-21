#pragma once
#include "LuaBinder.h"
#include <array>
#include <memory>
#include <vector>

namespace Moho {
class AiAttackerLuaBindings {
public:
    explicit AiAttackerLuaBindings(LuaInitGroups&);
    static const std::array<LuaBinding,17> entries;
private:
    std::vector<std::unique_ptr<CScrLuaInitForm>> mForms;
};
} // namespace Moho
