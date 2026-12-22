#pragma once
#include "LuaBinder.h"

namespace Moho {
class UserOrderContext;
class STIMap;

// The controller and map are borrowed for the lifetime of this user state.
class UnitPlacementLua {
public:
    UnitPlacementLua(LuaInitGroups&,UserOrderContext&,const STIMap&);
private:
    static int Create(lua_State*);
    UserOrderContext& mOrders;
    const STIMap& mMap;
    CScrLuaBinder mCreate;
};
} // namespace Moho
