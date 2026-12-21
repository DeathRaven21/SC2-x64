#include "UnitBuffLua.h"
#include "AiBuilder.h"
#include "AiAttackerImpl.h"
#include "BuilderArm.h"
#include "CUnitCommand.h"
#include "LuaVectors.h"
#include "UnitBlueprint.h"
#include "UnitWeapon.h"
#include "WeaponBlueprint.h"
#include "WeaponLua.h"
#include <cstdint>
#include "AniLuaInternal.h"
#include "EntityClass.h"
#include "EntityLua.h"
#include "Unit.h"

namespace Moho {
namespace {
int IsDeadForever(lua_State* L) {                                             // 0x7741c0
    auto* entity=Entity::Require(L,1);
    bool dead=entity->mVariable.mUnknown115;
    if (dead) {
        // Unit's secondary vtable slot +0x8c asks its primary one for state 51.
        if (auto* unit=entity->AsUnit()) dead=!unit->HasState(51);
    }
    lua_pushboolean(L,dead);
    return 1;
}

int SetExperienceGainMultiplier(lua_State* L) {                              // 0x7c2a50
    auto* unit=Unit::Require(L,1);
    unit->GetAttributes().mValues[26]=LuaArgument(L,2).ToNumber();             // +0x98
    return 0;
}

int GetFocusUnit(lua_State* L) {                                              // 0x7c12b0
    auto* target=Unit::Require(L,1)->mBuildTarget.Get();
    auto* unit=target ? target->AsUnit():nullptr;
    if (!unit || !unit->GetLuaObject().PushArgument(L).State()) lua_pushnil(L);
    return 1;
}

unsigned ObjectIndex(LuaArgument arg) {
    // The x87 conversion truncates to 64 bits and the lookup uses the low word.
    float f=arg.ToNumber();
    return f>=-0x1p63f && f<0x1p63f ? unsigned(std::int64_t(f)) : 0;
}

int GetBuildArmManipulator(lua_State* L) {                                    // 0x7c09e0
    auto* builder=Unit::Require(L,1)->mBuilder;
    auto index=ObjectIndex(LuaArgument(L,2));
    auto* arm=builder ? builder->GetArm(index):nullptr;
    if (!arm || !arm->Table().PushArgument(L).State()) lua_pushnil(L);
    return 1;
}

int SetAttackerEnableState(lua_State* L) {                                     // 0x7c1440
    auto* unit=Unit::Require(L,1);
    if (lua_isboolean(L,2) && unit->mAttacker)
        unit->mAttacker->SetAttackEnabled(lua_toboolean(L,2));
    return 0;
}

template<bool reset> int WeaponPriorities(lua_State* L) {                    // 0x7c1cb0, 0x7c2070
    auto* unit=Unit::Require(L,1);
    if (!reset && !lua_istable(L,2)) return 0;
    auto apply=[&](UnitWeapon* weapon) {
        if (!weapon) return;
        if constexpr (reset) weapon->ResetTargetPriorities();
        else ReadWeaponPriorities(L,*weapon);                                 // 0x7c0060
    };
    // Reset tests slot two for nil but still reads the selector from slot
    // three. The original's first conversion accepts numbers as label text.
    if (lua_isnoneornil(L,reset?2:3)) {
        for (unsigned i=0;i<unit->WeaponCount();++i) apply(unit->WeaponAt(i));
    } else if (lua_isstring(L,3)) {
        apply(unit->WeaponByLabel(lua_tostring(L,3)));
    }
    return 0;
}

int GetTargetEntity(lua_State* L) {                                           // 0x7c2290
    auto* attacker=Unit::Require(L,1)->mAttacker;
    auto* target=attacker ? attacker->DesiredTarget().Resolve():nullptr;
    if (!target || !target->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

int GetAttacker(lua_State* L) {                                               // 0x7c2d30
    auto* attacker=dynamic_cast<CAiAttackerImpl*>(Unit::Require(L,1)->mAttacker);
    if (attacker) attacker->PushToLua(L);
    else lua_pushnil(L);
    return 1;
}

int SetAttackerEnabled(lua_State* L) {                                        // 0x7c2e80
    auto* unit=Unit::Require(L,1);
    bool enabled=LuaArgument(L,2).ToBoolean();
    if (unit->mAttacker) unit->mAttacker->SetAttackEnabled(enabled);
    return 0;
}

int GetWeapon(lua_State* L) {                                                 // 0x7c15c0
    auto* attacker=Unit::Require(L,1)->mAttacker;
    LuaArgument arg(L,2);
    UnitWeapon* weapon=nullptr;
    if (attacker) {
        if (arg.IsNumber()) weapon=attacker->WeaponAt(ObjectIndex(arg)-1);
        else if (arg.Type()==LUA_TSTRING) weapon=attacker->WeaponByLabel(arg.ToString());
    }
    if (!weapon || !weapon->Table().PushArgument(L).State()) lua_pushnil(L);
    return 1;
}

int GetUnitWeaponBlueprint(lua_State* L) {                                    // 0x7c1800
    auto* unit=Unit::Require(L,1);
    const char* label=LuaArgument(L,2).ToString();
    if (auto* bp=unit->GetUnitBlueprint(); bp && label) {
        // Fetching a blueprint may enter Lua. Keep the original pointer snapshot.
        const auto weapons=bp->mResolvedWeapons;
        for (auto* weapon:weapons) if (weapon && weapon->mLabel==label) {
            if (!weapon->GetLuaObject(L).PushArgument(L).State()) lua_pushnil(L);
            return 1;
        }
    }
    lua_pushnil(L);
    return 1;
}

int GetWeaponCount(lua_State* L) {                                            // 0x7c1b50
    lua_pushnumber(L,float(int(Unit::Require(L,1)->WeaponCount())));
    return 1;
}

int SetUnSelectable(lua_State* L) {                                           // 0x7c6750
    auto& states=Unit::Require(L,1)->mUnitVariable.mUnknown20;
    constexpr long long mask=1LL<<UNITSTATE_UnSelectable;
    if (LuaArgument(L,2).ToBoolean()) states|=mask;
    else states&=~mask;
    return 0;
}

int SetDoNotTarget(lua_State* L) {                                            // 0x7c68c0
    auto& flags=Unit::Require(L,1)->mVariable.mUnknown18;
    if (LuaArgument(L,2).ToBoolean()) flags|=2;
    else flags&=~2;
    return 0;
}

int SetEntityRegenRate(lua_State* L) {                                        // 0x7781d0
    auto* entity=Entity::Require(L,1);
    entity->mVariable.mUnknown1C[2]=LuaArgument(L,2).ToNumber();                // +0x94
    return 0;
}

int SetUnitRegenRate(lua_State* L) {                                          // 0x7c9720
    auto* unit=Unit::Require(L,1);
    auto rate=LuaArgument(L,2).ToNumber();
    unit->GetAttributes().mValues[24]=rate<0 ? 0:rate;
    return 0;
}

int RevertRegenRate(lua_State* L) {                                           // 0x7c98b0
    auto& attrs=Unit::Require(L,1)->GetAttributes();
    if (attrs.mBlueprint) attrs.mValues[24]=attrs.mBlueprint->mDefense.mRegenRate;
    return 0;
}

int GetRallyPoint(lua_State* L) {                                              // 0x7d4d70
    auto* builder=Unit::Require(L,1)->mBuilder;
    auto* command=builder ? builder->At(0):nullptr;
    if (!command || !SCR_VectorObject(L,command->mTarget.Position(false)).PushArgument(L).State())
        lua_pushnil(L);
    return 1;
}

// These methods access the two replicated values at +0x328 and +0x32c.
template<unsigned Index> int SetShieldValue(lua_State* L) {
    auto* unit=Unit::Require(L,1);
    unit->mUnitVariable.mUnknown2C[Index]=LuaArgument(L,2).ToNumber();
    return 0;
}

template<unsigned Index> int GetShieldValue(lua_State* L) {
    lua_pushnumber(L,Unit::Require(L,1)->mUnitVariable.mUnknown2C[Index]);
    return 1;
}

template<void (IAiBuilder::*Set)(bool)> int SetBuilderFlag(lua_State* L) {
    auto* unit=Unit::Require(L,1);
    bool enabled=LuaArgument(L,2).ToBoolean();
    if (auto* builder=unit->mBuilder) (builder->*Set)(enabled);
    return 0;
}

const LuaBinding units[]{
    {"SetBuilderAutoRepair","Unit:SetBuilderAutoRepair( enabled )",               // 0x7c0720
        ani_lua::Invoke<SetBuilderFlag<&IAiBuilder::EnableRepairTasks>>},
    {"BuildManipulatorsSetEnabled","Unit:BuildManipulatorsSetEnabled( enabled )", // 0x7c0880
        ani_lua::Invoke<SetBuilderFlag<&IAiBuilder::SetArmsEnabled>>},
    {"GetBuildArmManipulator","Unit:GetBuildArmManipulator( index )",ani_lua::Invoke<GetBuildArmManipulator>},
    {"GetFocusUnit","GetFocusUnit(self)",ani_lua::Invoke<GetFocusUnit>},
    {"SetAttackerEnableState","SetAttackerEnableState(self,enabled) -- enable/disables the Attacker.",
        ani_lua::Invoke<SetAttackerEnableState>},
    {"GetWeapon","GetWeapon(self,[index/label]) -- return the index'th weapon of this unit. "
        "Index must be between 1 and self:GetWeaponCount(), inclusive.",ani_lua::Invoke<GetWeapon>},
    {"GetUnitWeaponBlueprint","GetUnitWeaponBlueprint(self,label) -- Gets a weapon blueprint by label.",
        ani_lua::Invoke<GetUnitWeaponBlueprint>},
    {"GetWeaponCount","GetWeaponCount(self) -- return the number of weapons on this unit. "
        "Note that dummy weapons are not included in the count, so this may differ from the number of weapons defined in the unit's blueprint.",
        ani_lua::Invoke<GetWeaponCount>},
    {"SetWeaponTargetPriorities","SetWeaponTargetPriorities(self, priorityTable, [index/label] ) -- Set the targeting priorities for all weapons on this unit, or for a specific weapon, by label or index.",ani_lua::Invoke<WeaponPriorities<false>>},
    {"ResetWeaponTargetPriorities","ResetWeaponTargetPriorities(self, [index/label] ) -- Reset the targeting priorities to initial blueprint values for all weapons on this unit, or for a specific weapon, by label or index.",ani_lua::Invoke<WeaponPriorities<true>>},
    {"GetTargetEntity","Return our target unit if we have one",ani_lua::Invoke<GetTargetEntity>},
    {"GetAttacker","GetAttacker() - get the tactical attack manager object of this unit",ani_lua::Invoke<GetAttacker>},
    {"SetAttackerEnabled","SetAttackerEnabled(bool) - enable/disable the attacker ai and acquire target",ani_lua::Invoke<SetAttackerEnabled>},
    {"SetExperienceGainMultiplier","SetExperienceGainMultiplier(frac) -- Set the unit experience gain multiplier.",
        ani_lua::Invoke<SetExperienceGainMultiplier>},
    {"SetUnSelectable","SetUnSelectable(unit, flag)",ani_lua::Invoke<SetUnSelectable>},
    {"SetDoNotTarget","SetDoNotTarget(unit, flag)",ani_lua::Invoke<SetDoNotTarget>},
    {"SetRegenRate","unit:SetRegenRate(rate) -- Set the regen rate of a unit.",ani_lua::Invoke<SetUnitRegenRate>},
    {"RevertRegenRate","Restore regen rate of the unit back to blueprint spec.",ani_lua::Invoke<RevertRegenRate>},
    {"GetRallyPoint","Get the rally point for the factory",ani_lua::Invoke<GetRallyPoint>},
    {"SetShieldCurrentValue","Set the shield's current value",ani_lua::Invoke<SetShieldValue<1>>},
    {"SetShieldMaxValue","Set the shield's max value",ani_lua::Invoke<SetShieldValue<2>>},
    {"GetShieldCurrentValue","Get the shield current value",ani_lua::Invoke<GetShieldValue<1>>},
    {"GetShieldMAxValue","Get the shield max value",ani_lua::Invoke<GetShieldValue<2>>}
};
const LuaBinding methods[]{
    {"IsDeadForever","Entity:IsDeadForever() -- returns if the unit is dead with no chance for resurrection",
        ani_lua::Invoke<IsDeadForever>},
    {"SetRegenRate","Entity:SetRegenRate(rate)",ani_lua::Invoke<SetEntityRegenRate>}
};
} // namespace

UnitBuffLuaBindings::UnitBuffLuaBindings(LuaInitGroups& groups) {
    for (auto& method:units)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Unit",&UnitMethods()));
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Entity",&EntityMethods()));
}
} // namespace Moho