#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class Sim;

class ReconBlipBindings {
public:
    explicit ReconBlipBindings(LuaInitGroups&,Sim* =nullptr);
private:
    CScrLuaClassBinder mClass;
    CScrLuaBaseClassSpec mBase;
    std::vector<std::unique_ptr<CScrLuaBinder>> mMethods;
};
} // namespace Moho
