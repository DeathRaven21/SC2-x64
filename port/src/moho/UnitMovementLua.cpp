#include "UnitMovementLua.h"
#include "AniLuaInternal.h"
#include "EntityClass.h"
#include "NavigationAgent.h"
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
