#include "EntityGeometryLua.h"
#include "AniLuaInternal.h"
#include "EntityBoneLua.h"
#include "EntityLua.h"
#include "EntitySpatial.h"
#include "LuaVectors.h"
#include "Unit.h"
#include <algorithm>

namespace Moho {
namespace {
using ani_lua::Invoke;
using Vec=gpg::Vector3;

int Components(lua_State* L,Vec v) {
    lua_pushnumber(L,v.x);
    lua_pushnumber(L,v.y);
    lua_pushnumber(L,v.z);
    return 3;
}

VTransform BonePose(lua_State* L,const Entity& entity) {
    return entity.WorldPose(LuaBoneIndex(entity,LuaArgument(L,2)));
}

int GetBonePosition(lua_State* L) {                                          // 0x773cf0
    auto pose=BonePose(L,*Entity::Require(L,1));
    SCR_VectorObject(L,pose.position).PushArgument(L);
    return 1;
}

int GetBoneDirection(lua_State* L) {                                         // 0x773f40
    auto pose=BonePose(L,*Entity::Require(L,1));
    return Components(L,pose.rotation.Rotate({0,0,1}));
}

template<bool deadOnly>
int Resurrectable(lua_State* L) {                                            // 0x774320, 0x774480
    auto* entity=Entity::Require(L,1);
    auto* unit=entity->AsUnit();
    lua_pushboolean(L,(!deadOnly || entity->mVariable.mUnknown115) && unit && unit->HasState(51));
    return 1;
}

int GetFootPrintSize(lua_State* L) {                                         // 0x774db0
    auto* footprint=Entity::Require(L,1)->GetFootprint();
    lua_pushnumber(L,footprint ? std::max(footprint->mSizeX,footprint->mSizeZ):0);
    return 1;
}

int GetCollisionExtents(lua_State* L) {                                      // 0x775e20
    auto* entity=Entity::Require(L,1);
    auto* shape=entity->mSpatial ? entity->mSpatial->collision.get():nullptr;
    if (!shape) lua_pushnil(L);
    else {
        auto box=shape->Bounds();
        lua_newtable(L);
        SCR_VectorObject(L,box.low).PushArgument(L);
        lua_setfield(L,-2,"Min");
        SCR_VectorObject(L,box.high).PushArgument(L);
        lua_setfield(L,-2,"Max");
    }
    return 1;
}

int GetPositionXYZ(lua_State* L) {                                           // 0x77b4b0
    auto* entity=Entity::Require(L,1);
    return Components(L,lua_gettop(L)>1 ? BonePose(L,*entity).position:entity->mVariable.mTransform28.position);
}

const LuaBinding methods[]={
    {"GetBonePosition","Entity:GetBonePosition(bone_name)",Invoke<GetBonePosition>},
    {"GetBoneDirection","Entity:GetBoneDirection(bone_name)",Invoke<GetBoneDirection>},
    {"IsDeadForNow","Entity:IsDeadForever() -- returns if the unit is dead with no chance for resurrection",
     Invoke<Resurrectable<true>>},
    {"IsResurrectable","Entity:IsResurrectable() -- returns if the unit is resurrectable or not",
     Invoke<Resurrectable<false>>},
    {"GetFootPrintSize","Entity:GetFootPrintSize()",Invoke<GetFootPrintSize>},
    {"GetCollisionExtents","Entity:GetCollisionExtents()",Invoke<GetCollisionExtents>},
    {"GetPositionXYZ","Entity:GetPositionXYZ([bone_name])",Invoke<GetPositionXYZ>},
};
} // namespace

EntityGeometryBindings::EntityGeometryBindings(LuaInitGroups& groups) {
    Entity::RegisterReflection();
    for (auto& m:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,m,"Entity",&EntityMethods()));
}
} // namespace Moho
