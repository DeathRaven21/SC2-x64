#include "EntityQueryLua.h"
#include "AniLuaInternal.h"
#include "AimMath.h"
#include "EntityBoneLua.h"
#include "Entity.h"
#include "EntityBlueprint.h"
#include "EntityLua.h"
#include "EntitySpatial.h"
#include "LuaTable.h"
#include "LuaVectors.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

int Push(lua_State* L,const LuaObject& value) {
    if (!value.PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

template<bool required>
int GetBlueprint(lua_State* L) {
    auto* entity=required ? Entity::Require(L,1):OptionalEntity(L,1);
    auto* bp=entity ? entity->mConstant.mBlueprint:nullptr;
    return Push(L,bp ? bp->GetLuaObject(L):LuaObject{});
}

int GetOrientation(lua_State* L) {                                            // 0x77a2b0
    auto q=Entity::Require(L,1)->mVariable.mTransform28.rotation;
    return Push(L,SCR_VectorObject(L,draw::Rotation{q.w,q.x,q.y,q.z}));
}

int GetHeading(lua_State* L) {                                                 // 0x77aa60
    if (auto* entity=OptionalEntity(L,1)) {
        auto q=lua_gettop(L)>1 ? entity->WorldPose(LuaBoneIndex(*entity,LuaArgument(L,2))).rotation
                               : entity->mVariable.mTransform28.rotation;
        lua_pushnumber(L,float(draw::AimHeading(q)));
    }
    return 1;
}

int GetPosition(lua_State* L) {                                               // 0x77b170
    auto* entity=OptionalEntity(L,1);
    if (!entity) return Push(L,SCR_VectorObject(L,gpg::Vector3{}));
    if (lua_gettop(L)>1) {
        int bone=-1;
        if (lua_type(L,2)==LUA_TNUMBER) bone=LuaArgument(L,2).ToInteger();
        else if (lua_isstring(L,2)) bone=entity->FindBone(lua_tostring(L,2));
        return Push(L,SCR_VectorObject(L,entity->WorldPose(bone).position));
    }
    // Only the form without a bone shares a vector. References retained
    // by Lua scripts must see subsequent updates to the three components.
    auto p=entity->mVariable.mTransform28.position;
    if (!entity->mSpatial) entity->mSpatial=std::make_unique<EntitySpatialState>();
    auto& position=entity->mSpatial->cachedPosition;
    if (!LuaIsTable(position) || !position.PushArgument(L).IsPresent()) {
        position=SCR_VectorObject(L,p);
        return Push(L,position);
    }
    int index=1;
    for (float v:{p.x,p.y,p.z}) {
        lua_pushnumber(L,gpg::LoadX87(v));
        lua_rawseti(L,-2,index++);
    }
    return 1;
}

const LuaBinding methods[]={
    {"GetBlueprint","blueprint = Entity:GetBlueprint()",Invoke<GetBlueprint<false>>}, // 0x773850
    {"GetPosition","Entity:GetPosition([bone_name])",Invoke<GetPosition>},
    {"GetOrientation","Entity:GetOrientation()",Invoke<GetOrientation>},
    {"GetHeading","Entity:GetHeading()",Invoke<GetHeading>},
};
const LuaBinding blueprint{"GetBlueprint","blueprint = GetBlueprint(entity)",
                           Invoke<GetBlueprint<true>>};                       // 0x773a00
} // namespace

EntityQueryBindings::EntityQueryBindings(LuaInitGroups& groups) {
    Entity::RegisterReflection();
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Entity",&EntityMethods()));
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,blueprint));
}
} // namespace Moho
