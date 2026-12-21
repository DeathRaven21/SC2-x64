#include "EntityStateLua.h"
#include "AniLuaInternal.h"
#include "EntityClass.h"
#include "EntityDisplay.h"
#include "EntityLua.h"
#include "LuaDiagnostic.h"
#include "LuaVectors.h"
#include "NavigationAgent.h"
#include "SimLog.h"
#include "Unit.h"
#include "../gpg/FloatMath.h"
#include <type_traits>

namespace Moho {
namespace {
using ani_lua::Invoke;

template<class T,unsigned index>
int Health(lua_State* L) {
    auto value=T::Require(L,1)->mVariable.mUnknown1C[index];
    if constexpr (std::is_same_v<T,Unit>) value=gpg::LoadX87(value);
    lua_pushnumber(L,value);
    return 1;
}

int GetFractionComplete(lua_State* L) {                                        // 0x777630
    lua_pushnumber(L,Entity::Require(L,1)->mVariable.mUnknown64);
    return 1;
}

int SetMaxHealth(lua_State* L) {                                               // 0x778060
    Entity::Require(L,1)->mVariable.mUnknown1C[1]=LuaArgument(L,2).ToNumber();
    return 0;
}

template<bool absolute>
int ChangeHealth(lua_State* L) {
    auto* e=Entity::Require(L,1);
    auto* source=lua_isnil(L,2) ? nullptr:RequireScriptObject<Entity>(L,2,true);
    float delta=LuaArgument(L,3).ToNumber();
    if constexpr (absolute) delta-=e->mVariable.mUnknown1C[0];
    else SIM_Log(*e->mSim,"Entity[0x%08x]:AdjustHealth(%.5f)\n",e->mConstant.mEntity.value,double(delta));
    e->AdjustHealth(source,delta);
    return 0;
}

template<void (*apply)(Entity&,EVisibilityMode)>
int SetVisibility(lua_State* L) {
    auto* e=Entity::Require(L,1);
    EVisibilityMode mode{};
    auto* name=LuaArgument(L,2).ToString();
    LuaSetEnum(L,gpg::REF_MakeDynamic(&mode),name ? name:"");
    apply(*e,mode);
    return 0;
}

int GetScale(lua_State* L) {                                                   // 0x77c7c0
    auto& scale=Entity::Require(L,1)->mVariable.mUnknown0C;
    lua_pushnumber(L,scale.x);
    lua_pushnumber(L,scale.y);
    lua_pushnumber(L,scale.z);
    return 3;
}

int SetScale(lua_State* L) {                                                   // 0x77c940
    auto* e=Entity::Require(L,1);
    float x=LuaArgument(L,2).ToNumber();
    e->mVariable.mUnknown0C=lua_gettop(L)==2 ? gpg::Vector3{x,x,x}:
        gpg::Vector3{x,LuaArgument(L,3).ToNumber(),LuaArgument(L,4).ToNumber()};
    e->mDirty.MoveToTailOf(&e->mSim->mDirty);
    if (!e->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

template<bool rotation>
int SetTransform(lua_State* L) {
    auto* e=Entity::Require(L,1);
    // Each setter preserves the other component from the current simulation
    // transform, even when an earlier change is still pending.
    auto pose=e->mVariable.mTransform28;
    if constexpr (rotation) {
        auto q=SCR_ReadRotation(LuaObject(L,2));
        pose.rotation={q.w,q.x,q.y,q.z};
    } else pose.position=SCR_ReadVector3(LuaObject(L,2));
    e->SetPending(pose,1.f);
    if (auto* u=e->AsUnit();u && u->mNavigationAgent) {
        if constexpr (rotation) {
            auto q=pose.rotation;
            u->mNavigationAgent->SetFacing({(q.z*q.x+q.y*q.w)*2.f,1.f-(q.y*q.y+q.x*q.x)*2.f});
        } else {
            auto p=pose.position;
            u->mNavigationAgent->SetPosition({p.x,p.y,gpg::LoadX87(p.z)},false);
        }
    }
    if (LuaArgument(L,3).ToBoolean()) {
        e->ApplyPending();
        e->ApplyPending();
    }
    return 0;
}

const LuaBinding methods[]={
    {"GetFractionComplete","Entity:GetFractionComplete()",Invoke<GetFractionComplete>},
    {"GetHealth","Entity:GetHealth()",Invoke<Health<Entity,0>>},               // 0x777bb0
    {"GetMaxHealth","Entity:GetMaxHealth()",Invoke<Health<Entity,1>>},         // 0x777cf0
    {"SetMaxHealth","Entity:SetMaxHealth(maxhealth)",Invoke<SetMaxHealth>},
    {"AdjustHealth","Entity:AdjustHealth(instigator, delta)",Invoke<ChangeHealth<false>>}, // 0x777950
    {"SetHealth","Entity:SetHealth(instigator,health)",Invoke<ChangeHealth<true>>}, // 0x777e30
    {"SetVizToFocusPlayer","SetVizToFocusPlayer(type)",Invoke<SetVisibility<SetOwnerVisibility>>}, // 0x7786f0
    {"SetVizToEnemies","SetVizToEnemies(type)",Invoke<SetVisibility<SetEnemyVisibility>>}, // 0x778860
    {"SetVizToAllies","SetVizToAllies(type)",Invoke<SetVisibility<SetAllyVisibility>>}, // 0x7789d0
    {"SetVizToNeutrals","SetVizToNeutrals(type)",Invoke<SetVisibility<SetNeutralVisibility>>}, // 0x778b40
    {"GetScale","Entity:GetScale() -> sx,sy,sz -- return current draw scale of this entity",Invoke<GetScale>},
    {"SetScale","Entity:SetScale(s) or Entity:SetScale(sx,sy,sz)",Invoke<SetScale>},
    {"SetPosition","Entity:SetPosition(vector,[immediate])",Invoke<SetTransform<false>>}, // 0x77af00
    {"SetOrientation","Entity:SetOrientation(orientation, immediately )",Invoke<SetTransform<true>>}, // 0x77a450
};
const LuaBinding units[]={
    {"GetHealth","GetHealth(self)",Invoke<Health<Unit,0>>},                     // 0x7c2400
    {"GetMaxHealth","GetMaxHealth(self)",Invoke<Health<Unit,1>>},             // 0x7c25b0
};
} // namespace

EntityStateBindings::EntityStateBindings(LuaInitGroups& groups) {
    Unit::RegisterReflection();
    SIM_RegisterEnums();
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Entity",&EntityMethods()));
    for (auto& method:units)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Unit",&UnitMethods()));
}
} // namespace Moho
