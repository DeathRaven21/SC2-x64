#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class EntityQueryBindings {
public:
    explicit EntityQueryBindings(LuaInitGroups&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
