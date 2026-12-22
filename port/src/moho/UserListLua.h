#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class UserOrderContext;

// List operations run in the player state. Changes are sent to the
// simulation driver and leave the current player snapshot untouched.
class UserListLuaBindings {
public:
    UserListLuaBindings(LuaInitGroups&,UserOrderContext&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
