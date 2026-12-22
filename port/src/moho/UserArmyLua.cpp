#include "UserArmyLua.h"
#include "AniLuaInternal.h"
#include "LuaBindings.h"
#include "UserOrder.h"
#include "UserResearch.h"
#include <cstring>
#include <iterator>

namespace Moho {
UserArmy* ResolveUserArmy(const UserArmyContext* player,lua_State* L,int slot) {
    if (!player) return nullptr;
    // Numeric strings are names. Only a numeric value selects a one-based
    // slot. Multiple case-insensitive name matches favor the first army.
    if (lua_type(L,slot)==LUA_TNUMBER) {
        int index=LuaArgument(L,slot).ToInteger();
        return index>0 ? player->Army(unsigned(index-1)) : nullptr;
    }
    if (lua_type(L,slot)==LUA_TSTRING) {
        const char* name=lua_tostring(L,slot);
        for (auto* army:player->armies)
            if (army && !_stricmp(army->mConstant.mArmyName.c_str(),name)) return army;
    }
    return nullptr;
}

namespace {
template<bool (IArmy::*test)(unsigned) const> int Relation(lua_State* L) {
    auto* player=static_cast<UserOrderContext*>(LuaBindingContext(L))->player;
    if (!player) return 0;
    auto* a=ResolveUserArmy(player,L,1);
    auto* b=ResolveUserArmy(player,L,2);
    // The original assumes both lookups succeeded in an active session.
    if (!a || !b) return 0;
    lua_pushboolean(L,(a->*test)(b->mConstant.mIndex));
    return 1;
}

using ani_lua::Invoke;
const LuaBinding relations[]{
    {"IsAlly","IsAlly(army1,army2)",Invoke<Relation<&IArmy::IsAlly>>},          // 0xab38b0
    {"IsEnemy","IsEnemy(army1,army2)",Invoke<Relation<&IArmy::IsEnemy>>},       // 0xab39e0
    {"IsNeutral","IsNeutral(army1,army2)",Invoke<Relation<&IArmy::IsNeutral>>}  // 0xab3b10
};
} // namespace

void RegisterUserArmyLua(lua_State* L,UserOrderContext& orders) {
    RegisterLuaBindings(L,relations,unsigned(std::size(relations)),&orders);
}
} // namespace Moho
