#include "UnitStateLua.h"
#include "AniLuaInternal.h"
#include "CommandControl.h"
#include "EntityClass.h"
#include "GameRules.h"
#include "LuaDiagnostic.h"
#include "NavigationAgent.h"
#include "ResourceId.h"
#include "Sim.h"
#include "gpg/Str.h"
#include "Unit.h"
#include "UnitEnums.h"
#include "UnitInitialization.h"
#include <cstdint>

namespace Moho {
namespace {
using ani_lua::Invoke;

int SetBuildDisabled(lua_State* L) {                                         // 0x7c5310
    auto& unit=*Unit::Require(L,1);
    unit.mUnitVariable.mFlags68[5]=LuaArgument(L,2).ToBoolean();
    unit.mVariable.mUnknown116=true;
    return 0;
}

int SetIgnoreWorldForces(lua_State* L) {                                     // 0x7c5b60
    auto& unit=*Unit::Require(L,1);
    bool ignore=LuaArgument(L,2).ToBoolean();
    if (auto* agent=unit.mNavigationAgent) {
        if (ignore) agent->mFlagsA0|=4;
        else agent->mFlagsA0&=~4u;
    }
    return 0;
}

// This setter silently ignores unknown tokens. The corresponding
// IsUnitState query uses the diagnostic Lua enum converter instead.
int SetUnitState(lua_State* L) {                                             // 0x7c6a20
    auto& unit=*Unit::Require(L,1);
    EUnitState state{};
    auto ref=gpg::REF_MakeDynamic(&state);
    auto* name=LuaArgument(L,2).ToString();
    if (name && ref.mType->SetLexical(ref,name)) {
        unsigned shift=static_cast<unsigned char>(state);
        if (shift<64) {
            std::uint64_t mask=std::uint64_t(1)<<shift;
            auto& bits=unit.mUnitVariable.mUnknown20;
            if (LuaArgument(L,3).ToBoolean()) bits|=mask;
            else bits&=~mask;
        }
    }
    return 0;
}

int AddAbility(lua_State* L) {                                                // 0x7d6b70
    auto& unit=*Unit::Require(L,1);
    auto* name=LuaArgument(L,2).ToString();
    auto id=gpg::STR_ToLower(name ? name:"");
    auto* slot=lua_gettop(L)>=3 ? LuaArgument(L,3).ToString():"";
    if (auto* rules=unit.mSim ? unit.mSim->mRules:nullptr)
        if (auto* bp=rules->FindAbility(RResId(id.c_str())))
            AddUnitAbility(unit,*bp,slot ? slot:"");
    return 0;
}

int SetAbilityEnabled(lua_State* L) {                                        // 0x7d6df0
    auto& unit=*Unit::Require(L,1);
    const auto* id=LuaArgument(L,2).ToString();
    bool enabled=LuaArgument(L,3).ToBoolean();
    if (auto* ability=FindUnitAbility(unit,gpg::STR_ToLower(id?id:""))) ability->SetEnabled(enabled);
    // 0x7d6ef6 requests an entity update even for an absent ability.
    unit.mVariable.mUnknown116=true;
    return 0;
}

int IsAbilityActive(lua_State* L) {                                          // 0x7d6fa0
    auto& unit=*Unit::Require(L,1);
    const auto* id=LuaArgument(L,2).ToString();
    auto* ability=FindUnitAbility(unit,gpg::STR_ToLower(id?id:""));
    lua_pushboolean(L,ability && ability->mActivated);
    return 1;
}

int IsUnitAbilityState(lua_State* L) {                                       // 0x7d7150
    auto& unit=*Unit::Require(L,1);
    const auto* id=LuaArgument(L,2).ToString();
    auto* ability=FindUnitAbility(unit,gpg::STR_ToLower(id?id:""));
    EAbilityStateType state{};
    const auto* name=LuaArgument(L,3).ToString();
    // The enum conversion runs even when the ability ID was absent.
    LuaSetEnum(L,gpg::REF_MakeDynamic(&state),name?name:"");
    lua_pushboolean(L,ability && ability->mState==state);
    return 1;
}

int DisableAllAbilities(lua_State* L) {                                      // 0x7d7330
    Unit::Require(L,1)->DisableAllAbilities();
    return 0;
}

const LuaBinding methods[]={
    {"SetBuildDisabled","Unit:SetBuildDisabled()",Invoke<SetBuildDisabled>},
    {"SetIgnoreWorldForces","SetIgnoreWorldForces(unit, flag)",Invoke<SetIgnoreWorldForces>},
    {"SetUnitState","SetUnitState(name, bool)",Invoke<SetUnitState>},
    {"AddAbility","AddAbility( abilityId, [abilitySlot] )",Invoke<AddAbility>},
    {"SetAbilityEnabled","SetAbilityEnabled(abilityId, bool)",Invoke<SetAbilityEnabled>},
    {"IsAbilityActive","IsAbilityActive(abilityId)",Invoke<IsAbilityActive>},
    {"IsUnitAbilityState","IsUnitAbilityState(unit, abilityId, stateName)",Invoke<IsUnitAbilityState>},
    {"DisableAllAbilities","unit:DisableAllAbilities()",Invoke<DisableAllAbilities>},
};
} // namespace

UnitStateBindings::UnitStateBindings(LuaInitGroups& groups) {
    Unit::RegisterReflection();
    UNIT_RegisterEnums();
    SIM_RegisterEnums();
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Unit",&UnitMethods()));
}
} // namespace Moho
