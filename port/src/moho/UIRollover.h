#pragma once
#include "LuaBinder.h"

namespace Moho {
class UserOrderContext;
struct WorldCursor;

// Both references belong to the player view. Read the current sample at
// query time so no weak reference outlives its hovered entity.
class UIRolloverBindings {
public:
    UIRolloverBindings(LuaInitGroups&,const UserOrderContext&,const WorldCursor&);
    int GetRolloverInfo(lua_State*) const;                                      // 0xa41be0
    void Register(lua_State*);
private:
    const UserOrderContext& mOrders;
    const WorldCursor& mCursor;
    CScrLuaBinder mGet;
};
} // namespace Moho
