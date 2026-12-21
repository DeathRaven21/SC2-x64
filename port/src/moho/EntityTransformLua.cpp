#include "EntityTransformLua.h"
#include "AniLuaInternal.h"
#include "Camera.h"
#include "Entity.h"
#include "EntityLua.h"
#include "EntityOrnament.h"
#include "LuaVectors.h"
#include "NavigationAgent.h"
#include <cmath>

namespace Moho {
namespace {
using ani_lua::Invoke;

template<bool rotate>
int ChangeOrnament(lua_State* L) {                                           // 0x776510, 0x776730
    auto& entity=*Entity::Require(L,1);
    float value=LuaArgument(L,2).ToNumber();
    unsigned id=value>=-0x1p63f && value<0x1p63f ? unsigned(static_cast<long long>(value)):0;
    if constexpr (rotate) {
        auto q=SCR_ReadRotation(LuaObject(L,3));
        RotateOrnament(entity,id,{q.w,q.x,q.y,q.z});
    } else OffsetOrnament(entity,id,SCR_ReadVector3(LuaObject(L,3)));
    return 0;
}

int SetFractionComplete(lua_State* L) {                                      // 0x777770
    auto* entity=Entity::Require(L,1);
    entity->AdjustProgress(LuaArgument(L,2).ToNumber()-entity->mVariable.mUnknown64);
    return 0;
}

int SetOrientationHPR(lua_State* L) {                                        // 0x77a710
    auto* entity=Entity::Require(L,1);
    float pitch=LuaArgument(L,2).ToNumber();
    float yaw=LuaArgument(L,3).ToNumber();
    float roll=LuaArgument(L,4).ToNumber();
    bool immediate=LuaArgument(L,5).ToBoolean();
    auto q=draw::RotationFromMatrix(OrnamentAxes(yaw,pitch,roll));
    VTransform pose{{q.w,q.x,q.y,q.z},entity->mVariable.mTransform28.position};
    if (auto* nav=entity->GetNavigationAgent())
        nav->SetFacing({(q.z*q.x+q.y*q.w)*2.f,1.f-(q.y*q.y+q.x*q.x)*2.f});
    entity->SetPending(pose,1.f);
    if (immediate) {
        entity->ApplyPending();
        entity->ApplyPending();
    }
    return 0;
}

int GetIncidentHeadingToEntity(lua_State* L) {                               // 0x77ad10
    auto* first=OptionalEntity(L,1);
    auto* second=OptionalEntity(L,2);
    if (first && second) {
        auto a=first->mVariable.mTransform28.position;
        auto b=second->mVariable.mTransform28.position;
        lua_pushnumber(L,float(std::atan2(double(a.x)-b.x,double(a.z)-b.z)));
    }
    // With a missing object the script receives the existing top argument.
    return 1;
}

const LuaBinding methods[]={
    {"RotateOrnament","Entity:RotateOrnament(ornamentID, quaternion)",Invoke<ChangeOrnament<true>>},
    {"TranslateOrnament","Entity:TranslateOrnament(ornamentID, vector)",Invoke<ChangeOrnament<false>>},
    {"SetFractionComplete","Entity:SetFractionComplete(value)",Invoke<SetFractionComplete>},
    {"SetOrientationHPR","Entity:SetOrientationHPR(pitch,yaw,roll, immediately )",Invoke<SetOrientationHPR>},
    {"GetIncidentHeadingToEntity","Entity:GetIncidentHeadingToEntity(entity)",Invoke<GetIncidentHeadingToEntity>},
};
} // namespace

EntityTransformBindings::EntityTransformBindings(LuaInitGroups& groups) {
    Entity::RegisterReflection();
    for (auto& m:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,m,"Entity",&EntityMethods()));
}
} // namespace Moho
