#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class Sim;

class EntityIdentityBindings {
public:
    explicit EntityIdentityBindings(LuaInitGroups&,Sim* =nullptr);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
