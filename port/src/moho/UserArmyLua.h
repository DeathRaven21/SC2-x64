#pragma once
struct lua_State;

namespace Moho {
class UserArmy;
struct UserArmyContext;
class UserOrderContext;

UserArmy* ResolveUserArmy(const UserArmyContext*,lua_State*,int slot);          // 0xaae260
void RegisterUserArmyLua(lua_State*,UserOrderContext&);
} // namespace Moho
