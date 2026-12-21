#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class Sim;
class EntityForceBindings {
public:
    explicit EntityForceBindings(LuaInitGroups&,Sim* sim=nullptr);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
