#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class Sim;
class LightLuaBindings {
public:
    explicit LightLuaBindings(LuaInitGroups&,Sim* =nullptr);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
