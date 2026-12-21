#include "WarpLua.h"
#include "AniLuaInternal.h"
#include "Entity.h"
#include "LuaVectors.h"
#include "Unit.h"
#include "UnitWarp.h"

namespace Moho {
namespace {
int Warp(lua_State* L) {                                                      // 0x895b20
    auto* entity=Entity::Require(L,1);
    auto position=SCR_ReadVector3(LuaObject(L,2));
    VTransform pose{entity->mVariable.mTransform28.rotation,position};
    lua_settop(L,3);
    if (!lua_isnil(L,3)) {
        auto q=SCR_ReadRotation(LuaObject(L,3));
        pose.rotation={q.w,q.x,q.y,q.z};
    }
    // Entity slot +0x50. Projectiles, props and shields share Entity's
    // immediate transform path. Unit also adjusts the layer and motion.
    if (auto* unit=entity->AsUnit()) WarpUnitToPose(*unit,pose);
    else entity->SetPose(pose);
    return 0;
}

const LuaBinding warp{"Warp","Warp( unit, location, [orientation] )",ani_lua::Invoke<Warp>};
} // namespace

WarpLuaBindings::WarpLuaBindings(LuaInitGroups& groups)
    : mWarp(groups.sim,warp) {}
} // namespace Moho
