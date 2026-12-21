#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class Sim;

// Scenario scripts use these globals during SetupSession and army creation.
// SimBoot stores the Sim on the Lua registry, standalone hosts can bind one.
class ScenarioLuaBindings {
public:
    explicit ScenarioLuaBindings(LuaInitGroups&,Sim* =nullptr);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
