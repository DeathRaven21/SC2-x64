#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class Sim;

class SkirmishSetupLuaBindings {
public:
    explicit SkirmishSetupLuaBindings(LuaInitGroups&,Sim* =nullptr);
private:
    CScrLuaClassBinder mPlatoon;
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
