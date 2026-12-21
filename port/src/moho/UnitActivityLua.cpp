#include "UnitActivityLua.h"
#include "AniLuaInternal.h"
#include "BuildOccupancy.h"
#include "CommandControl.h"
#include "LuaVectors.h"
#include "RandomStream.h"
#include "SimArmy.h"
#include "SimLuaContext.h"
#include "EntityClass.h"
#include "EntityScript.h"
#include "NavigationAgent.h"
#include "Unit.h"
#include "UnitEnums.h"
#include <climits>

namespace Moho {
namespace {
using ani_lua::Invoke;

void IgnoreSteering(Unit& unit,bool enabled) {
    auto* agent=unit.mNavigationAgent;
    if (!agent || unit.mUnitVariable.mPathMove==PMT_Air) return;
    auto& nav=agent->mSteering;
    if (enabled) {
        nav.mFlags21|=1;
        nav.mSpeed=0;
    } else nav.mFlags21&=~1u;
}

int IsIdleState(lua_State* L) {                                               // 0x7c49b0
    lua_pushboolean(L,Unit::Require(L,1)->IsIdle());
    return 1;
}

enum State { Stunned,Invulnerable,Paused,BuildDisabled };
template<State which> int Query(lua_State* L) {
    auto* u=Unit::RequireLiveOrExpired(L,1);
    // Expired unit tables answer true for stunned and invulnerable.
    bool value;
    if constexpr (which==Stunned) value=!u || u->mUnitVariable.mUnknown04[2]!=0;
    if constexpr (which==Invulnerable) value=!u || u->mUnitVariable.mUnknown04[1]!=0;
    if constexpr (which==Paused) value=u && u->mUnitVariable.mFlags68[3];
    if constexpr (which==BuildDisabled) value=u && u->mUnitVariable.mFlags68[5];
    lua_pushboolean(L,value);
    return 1;
}
int SetPaused(lua_State* L) {                                                  // 0x7c5070
    SetCommandPaused(*Unit::Require(L,1),LuaArgument(L,2).ToBoolean());
    return 0;
}
int SetIgnoreFriction(lua_State* L) {                                         // 0x7c5a10
    auto* unit=Unit::Require(L,1);
    bool flag=LuaArgument(L,2).ToBoolean();
    if (auto* agent=unit->mNavigationAgent) {
        if (flag) agent->mFlagsA0|=2;
        else agent->mFlagsA0&=~2u;
    }
    return 0;
}
int SetIgnoreSteering(lua_State* L) {                                         // 0x7c5cb0
    IgnoreSteering(*Unit::Require(L,1),LuaArgument(L,2).ToBoolean());
    return 0;
}
int SetImmobile(lua_State* L) {                                               // 0x7c5e10
    auto& unit=*Unit::Require(L,1);
    bool flag=LuaArgument(L,2).ToBoolean();
    constexpr auto mask=1ll<<UNITSTATE_Immobile;
    if (flag) unit.mUnitVariable.mUnknown20|=mask;
    else unit.mUnitVariable.mUnknown20&=~mask;
    IgnoreSteering(unit,flag);
    return 0;
}
int StunTicks(float seconds) {
    float ticks=seconds*10.f;
    return ticks>=-0x1p31f && ticks<0x1p31f ? int(ticks):INT_MIN;
}

int SetStunned(lua_State* L) {                                                // 0x7c5fa0
    auto& unit=*Unit::Require(L,1);
    SetUnitStun(unit,StunTicks(LuaArgument(L,2).ToNumber()));
    return 0;
}
int SetInvulnerable(lua_State* L) {                                           // 0x7c6160
    auto& count=Unit::Require(L,1)->mUnitVariable.mUnknown04[1];
    if (LuaArgument(L,2).ToBoolean()) count=int(unsigned(count)+1);
    else {
        int next=int(unsigned(count)-1);
        count=next>0 ? next:0;
    }
    return 0;
}
template<unsigned index> int SetFlag(lua_State* L) {
    Unit::Require(L,1)->mUnitVariable.mFlags68[index]=LuaArgument(L,2).ToBoolean();
    return 0;
}
int IsValidTarget(lua_State* L) {                                             // 0x7c6e50
    lua_pushboolean(L,Unit::Require(L,1)->mUnitVariable.mFlags68[7]);
    return 1;
}
int GetCurrentExperience(lua_State* L) {                                      // 0x7c7250
    lua_pushnumber(L,float(Unit::Require(L,1)->mUnitVariable.mUnknown18));
    return 1;
}
int StunArea(lua_State* L) {                                                 // 0x7c62d0
    auto& sim=RequireLuaSimulation(L);
    auto index=LuaEffectArmy(sim,LuaArgument(L,1));
    auto center=SCR_ReadVector3(LuaObject(L,2));
    float radius=LuaArgument(L,3).ToNumber();
    float chance=lua_isnoneornil(L,4)?100.f:LuaArgument(L,4).ToNumber();
    // With no duration the original supplies one tick after conversion.
    int ticks=lua_isnoneornil(L,5)?1:StunTicks(LuaArgument(L,5).ToNumber());
    bool friendly=LuaArgument(L,6).ToBoolean();
    if (!sim.mOccupancy || !sim.mRandom) return 0;
    gpg::fastvector_n<SpatialHit,50> hits;
    sim.mOccupancy->QuerySphere({center,radius},0x100,hits);
    auto* source=index<sim.mArmies.size()?sim.mArmies[index]:nullptr;
    for (auto& hit:hits) {
        auto* unit=hit.entity ? hit.entity->AsUnit():nullptr;
        if (!unit) continue;
        if (!friendly && source && source->IsAlly(unit->ArmyIndex())) continue;
        // Every eligible target consumes one draw, even at zero and 100%.
        if (sim.mRandom->mTwister.Unit()*100.0<=chance) SetUnitStun(*unit,ticks);
    }
    return 0;
}

const LuaBinding stun={"StunArea","StunArea( army, position, radius, stunChance, stunDuration, affectFriendly )",
                       Invoke<StunArea>};
const LuaBinding methods[]={
    {"IsIdleState","IsIdleState(unit)",Invoke<IsIdleState>},
    {"IsStunned","IsStunned(unit)",Invoke<Query<Stunned>>},
    {"IsInvulnerable","IsInvulnerable(unit)",Invoke<Query<Invulnerable>>},
    {"IsPaused","Unit:IsPaused()",Invoke<Query<Paused>>},
    {"SetPaused","Unit:SetPaused()",Invoke<SetPaused>},
    {"IsBuildDisabled","Unit:IsBuildDisabled()",Invoke<Query<BuildDisabled>>},
    {"SetIgnoreFriction","SetIgnoreFriction(unit, flag)",Invoke<SetIgnoreFriction>},
    {"SetIgnoreSteering","SetIgnoreSteering(unit, flag)",Invoke<SetIgnoreSteering>},
    {"SetImmobile","SetImmobile(unit, flag)",Invoke<SetImmobile>},
    {"SetStunned","SetStunned(unit, time)",Invoke<SetStunned>},
    {"SetInvulnerable","SetInvulnerable(unit, invulnerable)",Invoke<SetInvulnerable>},
    {"SetIsValidTarget","SetIsValidTarget(self,bool)",Invoke<SetFlag<7>>},
    {"IsValidTarget","bool = IsValidTarget(self)",Invoke<IsValidTarget>},
    {"SetExperienceDisabled","unit:SetExperienceDisabled(bool)",Invoke<SetFlag<6>>},
    {"GetCurrentExperience","unit:GetCurrentExperience()",Invoke<GetCurrentExperience>},
};
} // namespace

void SetUnitStun(Unit& unit,int ticks) {
    auto& previous=unit.mUnitVariable.mUnknown04[2];
    if (!previous && ticks>0) CallEntityMethod(unit,"OnStunned",true);
    previous=ticks;
    unit.mVariable.mUnknown116=true;
    if (ticks>0) IgnoreSteering(unit,true);
}

StunAreaBinding::StunAreaBinding(LuaInitGroups& groups) : CScrLuaBinder(groups.sim,stun) {}

UnitActivityBindings::UnitActivityBindings(LuaInitGroups& groups) {
    Unit::RegisterReflection();
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Unit",&UnitMethods()));
}
} // namespace Moho
