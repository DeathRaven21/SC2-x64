#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class Sim;
class SimOrderLuaBindings {
public:
    explicit SimOrderLuaBindings(LuaInitGroups&,Sim* simulation=nullptr);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
