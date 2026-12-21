#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class EntityLifeBindings {
public:
    explicit EntityLifeBindings(LuaInitGroups&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
