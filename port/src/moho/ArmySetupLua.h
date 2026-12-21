#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class CommandLine;
class Sim;

class ArmySetupLuaBindings {
public:
    explicit ArmySetupLuaBindings(LuaInitGroups&,CommandLine* =nullptr,Sim* =nullptr);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
