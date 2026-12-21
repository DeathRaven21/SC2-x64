#pragma once
#include "AniLuaInternal.h"
#include "CategoryLua.h"
#include "GameRules.h"
#include "UnitBlueprint.h"
#include "UserUnit.h"

namespace Moho::user_query {
// These two callbacks are shared by the view's attack reticle and the
// independent construction and command panels.
inline int Blueprint(lua_State* L) {                                         // 0xab9ef0
    auto* bp=ani_lua::Require<UserUnit>(L)->mBlueprint;
    if (!bp || !bp->GetLuaObject(L).PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}
inline int CategoryContains(lua_State* L,RRuleGameRules* rules) {               // 0xaae5e0
    auto& category=AsEntityCategory(LuaObject(L,1));
    const REntityBlueprint* bp=nullptr;
    if (lua_isstring(L,2)) {
        if (rules) bp=rules->FindEntity(RResId(lua_tostring(L,2)));
    } else bp=RequireScriptObject<UserUnit>(L,2)->mBlueprint;
    lua_pushboolean(L,bp && category.mSet.Contains(unsigned(bp->mBlueprintOrdinal)));
    return 1;
}
} // namespace Moho::user_query
