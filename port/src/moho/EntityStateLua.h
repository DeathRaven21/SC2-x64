#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class EntityStateBindings {
public:
    explicit EntityStateBindings(LuaInitGroups&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
