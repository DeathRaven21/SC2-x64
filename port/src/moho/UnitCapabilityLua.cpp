#include "UnitCapabilityLua.h"
#include "AniLuaInternal.h"
#include "CategoryLua.h"
#include "CategoryMap.h"
#include "CommandControl.h"
#include "EntityClass.h"
#include "LuaDiagnostic.h"
#include "LuaVectors.h"
#include "NavigationAgent.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitEnums.h"
#include <type_traits>

namespace Moho {
namespace {
using ani_lua::Invoke;
using Command=ERuleBPUnitCommandCaps;
using Toggle=ERuleBPUnitToggleCaps;

template<class Caps> Caps ReadMask(lua_State* L) {
    Caps mask{};
    auto* name=LuaArgument(L,2).ToString();
    LuaSetEnum(L,gpg::REF_MakeDynamic(&mask),name ? name:"");
    return mask;
}

template<class Caps,bool add> int Change(lua_State* L) {
    auto& unit=*Unit::Require(L,1);
    auto mask=ReadMask<Caps>(L);
    auto& attrs=unit.GetAttributes();
    if constexpr (std::is_same_v<Caps,Command>) {
        auto bits=attrs.mCommandCaps;
        attrs.mCommandCaps=Command(add ? bits|mask : bits&~mask);
    } else {
        auto bits=attrs.mToggleCaps;
        attrs.mToggleCaps=Toggle(add ? bits|mask : bits&~mask);
    }
    unit.mVariable.mUnknown116=true;
    return 0;
}

template<class Caps> int Restore(lua_State* L) {
    auto& unit=*Unit::Require(L,1);
    auto& attrs=unit.GetAttributes();
    auto& general=attrs.mBlueprint->mGeneral;
    if constexpr (std::is_same_v<Caps,Command>) attrs.mCommandCaps=general.mCommandCaps;
    else attrs.mToggleCaps=general.mToggleCaps;
    unit.mVariable.mUnknown116=true;
    return 0;
}

template<class Caps> int Test(lua_State* L) {
    auto& unit=*Unit::Require(L,1);
    int mask=ReadMask<Caps>(L);
    // 0x7c8e94 and 0x7c9674 both test blueprint +0x5dc. Even
    // TestCommandCaps uses the original toggle bits.
    lua_pushboolean(L,(unit.GetUnitBlueprint()->mGeneral.mToggleCaps&mask)!=0);
    return 1;
}

int ScriptBitIndex(lua_State* L) {
    Toggle bits{};
    auto ref=gpg::REF_Make(&bits);
    const char* name=LuaArgument(L,2).ToString();
    if (!name || !ref.mType->SetLexical(ref,name)) return -1;
    // The game takes the highest bit for a combined mask no larger than 256.
    int mask=int(bits);
    if (mask<1 || mask>256) return -1;
    int index=0;
    while (mask!=1) { mask>>=1; ++index; }
    return index;
}

int GetScriptBit(lua_State* L) {                                              // 0x7c7a50
    auto* unit=Unit::Require(L,1);
    int index=ScriptBitIndex(L);
    if (index<0) return 0;
    lua_pushboolean(L,(unit->mUnitVariable.mUnknown1C&(1<<index))!=0);
    return 1;
}

int SetScriptBit(lua_State* L) {                                              // 0x7c7c20
    auto* unit=Unit::Require(L,1);
    int index=ScriptBitIndex(L);
    bool value=LuaArgument(L,3).ToBoolean();
    if (index>=0 && bool(unit->mUnitVariable.mUnknown1C&(1<<index))!=value)
        ToggleUnitScriptBit(*unit,index);
    return 0;
}

int ToggleScriptBit(lua_State* L) {                                           // 0x7c7dd0
    auto* unit=Unit::Require(L,1);
    int index=ScriptBitIndex(L);
    if (index>=0) ToggleUnitScriptBit(*unit,index);
    return 0;
}

int ToggleFireState(lua_State* L) {                                           // 0x7c7f60
    auto* unit=Unit::Require(L,1);
    auto& state=unit->GetAttributes().mFireState;
    state=EFireState(int(unsigned(state)+1)%3);
    unit->mVariable.mUnknown116=true;
    return 0;
}

int SetFireState(lua_State* L) {                                              // 0x7c80a0
    auto* unit=Unit::Require(L,1);
    auto& state=unit->GetAttributes().mFireState;
    EFireState desired{};
    auto ref=gpg::REF_Make(&desired);
    auto* name=LuaArgument(L,2).ToString();
    if (name && ref.mType->SetLexical(ref,name) && state!=desired) {
        state=desired;
        unit->mVariable.mUnknown116=true;
    }
    return 0;
}

int GetFireState(lua_State* L) {                                              // 0x7c8210
    lua_pushnumber(L,float(Unit::Require(L,1)->GetAttributes().mFireState));
    return 1;
}

int SetAutoMode(lua_State* L) {                                               // 0x7c8360
    Unit::Require(L,1)->mUnitVariable.mFlags68[0]=LuaArgument(L,2).ToBoolean();
    return 0;
}

template<bool add> int Restrict(lua_State* L) {                              // 0x7c84b0, 0x7c8640
    auto* unit=Unit::Require(L,1);
    LuaObject value(L,2);
    const auto& category=AsEntityCategory(value);
    auto& result=unit->GetAttributes().mCategory;
    if constexpr (add) MergeCategory(result,category);
    else result.mSet.Subtract(category.mSet);
    unit->mVariable.mUnknown116=true;
    return 0;
}

int RestoreBuildRestrictions(lua_State* L) {                                  // 0x7c87d0
    auto* unit=Unit::Require(L,1);
    auto& set=unit->GetAttributes().mCategory.mSet;
    set.mFirstWord=0;
    set.ResetStorage();
    unit->mVariable.mUnknown116=true;
    return 0;
}

int AddWorldForce(lua_State* L) {                                            // 0x7c90d0
    auto& unit=*Unit::Require(L,1);
    auto force=SCR_ReadVector2(LuaObject(L,2));
    if (auto* agent=unit.mNavigationAgent) {
        auto& correction=agent->mCorrection;
        correction.x+=force.x;
        correction.z=force.y+correction.z;
    }
    return 0;
}

const LuaBinding methods[]={
    {"AddBuildRestriction","Disallow building of these categories for this unit",Invoke<Restrict<true>>},
    {"RemoveBuildRestriction","Allow building of categories for this unit",Invoke<Restrict<false>>},
    {"RestoreBuildRestrictions","Restore buildable categories to that as defined in the blueprint",Invoke<RestoreBuildRestrictions>},
    {"GetScriptBit","Get the current toggle state of the script bit that matches the string",Invoke<GetScriptBit>},
    {"SetScriptBit","Set the script bit that matches the string to the desired state",Invoke<SetScriptBit>},
    {"ToggleScriptBit","Toggle the script bit that matches the string",Invoke<ToggleScriptBit>},
    {"ToggleFireState","Toggle the fire state for the retaliation state of the unit",Invoke<ToggleFireState>},
    {"SetFireState","Set a specific fire state for the retaliation state of the unit",Invoke<SetFireState>},
    {"GetFireState","Get the fire state for the unit",Invoke<GetFireState>},
    {"SetAutoMode","Set auto silo build mode to on/off",Invoke<SetAutoMode>},
    {"AddCommandCap","unit:AddCommandCap(capName) -- Add a command cap to a unit.",Invoke<Change<Command,true>>},
    {"RemoveCommandCap","unit:RemoveCommandCap(capName) -- Remove a command cap to a unit.",Invoke<Change<Command,false>>},
    {"RestoreCommandCaps","Restore the command caps of the unit back to blueprint spec.",Invoke<Restore<Command>>},
    {"TestCommandCaps","Test if a unit has this specified set to true in the blueprint spec.",Invoke<Test<Command>>},
    {"AddToggleCap","unit:AddToggleCap(capName) -- Add a toggle cap to a unit.",Invoke<Change<Toggle,true>>},
    {"AddWorldForce","unit:AddWorldForce(force) -- Add a gpnav world force to a unit.",Invoke<AddWorldForce>},
    {"RemoveToggleCap","unit:RemoveToggleCap(capName) -- Remove a toggle cap to a unit.",Invoke<Change<Toggle,false>>},
    {"RestoreToggleCaps","Restore the toggle caps of the unit back to blueprint spec.",Invoke<Restore<Toggle>>},
    {"TestToggleCaps","Test if a unit has this specified set to true in the blueprint spec.",Invoke<Test<Toggle>>},
};
} // namespace

UnitCapabilityBindings::UnitCapabilityBindings(LuaInitGroups& groups) {
    Unit::RegisterReflection();
    UNIT_RegisterEnums();
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Unit",&UnitMethods()));
}
} // namespace Moho
