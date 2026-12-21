#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
// Install before applying the simulation group, so unit scripts can set
// their consumption requests from OnStartBuild and OnStopBuild.
class UnitEconomyBindings {
public:
    explicit UnitEconomyBindings(LuaInitGroups&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
