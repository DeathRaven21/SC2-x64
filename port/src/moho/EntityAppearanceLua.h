#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class EntityAppearanceBindings {
public:
    explicit EntityAppearanceBindings(LuaInitGroups&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
