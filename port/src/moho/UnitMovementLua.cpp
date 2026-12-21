#include "UnitMovementLua.h"
#include "AniLuaInternal.h"
#include "BoundsTree.h"
#include "EntityClass.h"
#include "LuaVectors.h"
#include "NavigationAgent.h"
#include "UnitMotion.h"
#include "Unit.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

// UnitAttributes::mValues starts at +0x30. BuffAffects writes these
// independently of the active navigation descriptor.
enum Multiplier : unsigned {
    Speed=2,Acceleration=3,Turn=4,TurnDamping=5,Lift=6,BreakOffTrigger=7,BreakOffDistance=8
};

template<Multiplier slot> int SetMultiplier(lua_State* L) {
    auto& unit=*Unit::Require(L,1);
    unit.GetAttributes().mValues[slot]=LuaArgument(L,2).ToNumber();
    return 0;
}

int GetSpeedMult(lua_State* L) {                                             // 0x7cc8f0
    lua_pushnumber(L,Unit::Require(L,1)->GetAttributes().mValues[Speed]);
    return 1;
}

int RevertCollisionShape(lua_State* L) {                                     // 0x7cd2e0
    Unit::Require(L,1)->ResetCollision();
    return 0;
}

gpg::Vector3 ReadImpulse(lua_State* L) {
    return {LuaArgument(L,2).ToNumber(),LuaArgument(L,3).ToNumber(),LuaArgument(L,4).ToNumber()};
}

int RecoilImpulse(lua_State* L) {                                            // 0x7cd410
    auto* unit=Unit::Require(L,1);
    auto impulse=ReadImpulse(L);
    if (auto* motion=unit->mUnitMotion) motion->RecoilImpulse(impulse);
    return 0;
}

template<bool vector> int AddImpulse(lua_State* L) {                          // 0x7cd600, 0x7cd890
    auto* unit=Unit::Require(L,1);
    auto impulse=vector ? SCR_ReadVector3(LuaObject(L,2)):ReadImpulse(L);
    constexpr int opt=vector?3:5;
    bool ballistic=!lua_isnoneornil(L,opt) && LuaArgument(L,opt).ToBoolean();
    float gravity=lua_isnoneornil(L,opt+1)?std::numeric_limits<float>::max()
                                        :LuaArgument(L,opt+1).ToNumber();
    if (auto* motion=unit->mUnitMotion)
        motion->ApplyImpulse(impulse,ballistic,gravity);
    return 0;
}

int CalculateWorldPositionFromRelative(lua_State* L) {                        // 0x7c77b0
    auto* unit=Unit::Require(L,1);
    auto relative=SCR_ReadVector3(LuaObject(L,2));
    auto offset=unit->GetTransform().rotation.Rotate(relative);
    SCR_VectorObject(L,unit->GetPosition()+offset).Push();
    return 1;
}

int IsMobile(lua_State* L) {                                                  // 0x7ce4d0
    lua_pushboolean(L,Unit::Require(L,1)->HasUnitMotion());
    return 1;
}

int IsMoving(lua_State* L) {                                                  // 0x7ce620
    const auto& v=Unit::Require(L,1)->mVariable;
    lua_pushboolean(L,draw::CompareVectorBytes(v.mTransform28.position,v.mTransform44.position)!=0);
    return 1;
}

int SetNavMaxSpeedMultiplier(lua_State* L) {                                  // 0x83a6a0
    auto& unit=*Unit::Require(L,1);
    float value=LuaArgument(L,2).ToNumber();
    if (auto* agent=unit.mNavigationAgent) agent->SetSpeedScale(value);
    return 0;
}

int SetNavMaxTurnSpeedMultiplier(lua_State* L) {                              // 0x83a830
    auto& unit=*Unit::Require(L,1);
    float value=LuaArgument(L,2).ToNumber();
    if (auto* agent=unit.mNavigationAgent) {
        // Only the forward speed setter invalidates the group's speed.
        auto& steering=agent->mSteering;
        steering.mUnknown20=value;
        steering.mTurnRate=value*steering.mUnknown1C;
    }
    return 0;
}

const LuaBinding methods[]={
    {"SetSpeedMult","Set the speed multiplier of the unit",Invoke<SetMultiplier<Speed>>},
    {"GetSpeedMult","Get the speed multiplier of the unit",Invoke<GetSpeedMult>},
    {"SetLiftMult","Set the lift multiplier of the unit",Invoke<SetMultiplier<Lift>>},
    {"SetAccMult","Set the acceleration multiplier of the unit",Invoke<SetMultiplier<Acceleration>>},
    {"SetTurnMult","Set the turn multiplier of the unit",Invoke<SetMultiplier<Turn>>},
    {"SetTurnDampingMult","Set the turn damping multiplier of the unit",Invoke<SetMultiplier<TurnDamping>>},
    {"SetBreakOffTriggerMult","Set the break off trigger multiplier of the unit",Invoke<SetMultiplier<BreakOffTrigger>>},
    {"SetBreakOffDistanceMult","Set the break off distance multiplier of the unit",Invoke<SetMultiplier<BreakOffDistance>>},
    {"RevertCollisionShape","Revert the collision shape to the blueprint spec",Invoke<RevertCollisionShape>},
    {"RecoilImpulse","RecoilImpulse(self, x, y, z)",Invoke<RecoilImpulse>},
    {"AddImpulse","AddImpulse(self, x, y, z, makeBallistic, gravityOverride)",Invoke<AddImpulse<false>>},
    {"AddImpulseEx","AddImpulse(self, impulseVec, makeBallistic, gravityOverride)",Invoke<AddImpulse<true>>},
    {"CalculateWorldPositionFromRelative","Calculate the desired world position from the supplied relative vector from the center of the unit",Invoke<CalculateWorldPositionFromRelative>},
    {"IsMobile","bool IsMobile() - Is this a mobile unit?",Invoke<IsMobile>},
    {"IsMoving","bool IsMoving() - Is this unit moving?",Invoke<IsMoving>},
    {"SetNavMaxSpeedMultiplier","SetNavMaxSpeedMultiplier( value )",Invoke<SetNavMaxSpeedMultiplier>},
    {"SetNavMaxTurnSpeedMultiplier","SetNavMaxTurnSpeedMultiplier( value )",Invoke<SetNavMaxTurnSpeedMultiplier>},
};
} // namespace

UnitMovementBindings::UnitMovementBindings(LuaInitGroups& groups) {
    Unit::RegisterReflection();
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Unit",&UnitMethods()));
}
} // namespace Moho
