#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
struct ResourceFactoryHost;
class AnimatorLuaBindings {
public:
    explicit AnimatorLuaBindings(LuaInitGroups&,ResourceFactoryHost* resources=nullptr);
private:
    std::vector<std::unique_ptr<CScrLuaInitForm>> mForms;
};
} // namespace Moho
