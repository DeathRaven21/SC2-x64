#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class UserOrderContext;

// The context and the selected UI entities belong to the client. Keep it
// alive for the lifetime of functions installed into this user Lua state.
class UserOrderLuaBindings {
public:
    UserOrderLuaBindings(LuaInitGroups&,UserOrderContext&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
