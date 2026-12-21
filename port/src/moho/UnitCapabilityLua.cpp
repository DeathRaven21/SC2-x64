#include "UnitCapabilityLua.h"
#include "AniLuaInternal.h"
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
