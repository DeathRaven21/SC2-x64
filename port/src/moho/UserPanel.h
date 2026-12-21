#pragma once
#include "LuaObject.h"

namespace Moho {
class UserOrderContext;
class UserUnit;

// Bind inside the lifetime of the player's Lua state and order services.
// Refresh after publication to include units that joined the view this frame.
class UserPanel {
public:
    UserPanel(lua_State*,UserOrderContext&);
    bool Attach(UserUnit&) const;
    void AttachUnits() const;
private:
    lua_State* mState;
    UserOrderContext& mOrders;
    LuaObject mMethods,mBound;
};
} // namespace Moho
