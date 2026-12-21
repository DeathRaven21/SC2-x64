#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {

// UI units use their own prototype, independent of simulation unit methods.
LuaMetatableFactory& UserUnitMethods();                                       // 0xabe680
class UserUnitLuaBindings {
public:
    explicit UserUnitLuaBindings(LuaInitGroups&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};

} // namespace Moho
