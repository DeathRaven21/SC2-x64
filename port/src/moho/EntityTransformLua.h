#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class EntityTransformBindings {
public:
    explicit EntityTransformBindings(LuaInitGroups&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
