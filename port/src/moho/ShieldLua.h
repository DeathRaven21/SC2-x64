#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class Sim;
LuaMetatableFactory& ShieldMethods();                                          // 0x1577dec

class ShieldLuaBindings {
public:
    explicit ShieldLuaBindings(LuaInitGroups&,Sim* =nullptr);
    ShieldLuaBindings(LuaInitGroups& groups,Sim& sim) : ShieldLuaBindings(groups,&sim) {}
private:
    CScrLuaClassBinder mClass;
    CScrLuaBaseClassSpec mBase;
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
