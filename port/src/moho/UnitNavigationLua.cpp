#include "UnitNavigationLua.h"
#include "AiNavigator.h"
#include "AniLuaInternal.h"
#include "EntityClass.h"
#include "LuaDiagnostic.h"
#include "Unit.h"
#include "UnitComponents.h"
#include "UnitEnums.h"
#include "UnitNavigation.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

int GetNavigator(lua_State* L) {                                              // 0x7ce770
    auto* nav=dynamic_cast<CAiNavigatorImpl*>(Unit::Require(L,1)->mNavigator);
    if (nav) nav->PushTable(L);
    else lua_pushnil(L);
    return 1;
}

int GetVelocity(lua_State* L) {                                               // 0x7ce8c0
    auto v=Unit::Require(L,1)->GetVelocity();
    lua_pushnumber(L,v.x);
    lua_pushnumber(L,v.y);
    lua_pushnumber(L,v.z);
    return 3;
}

int SetMotionType(lua_State* L) {                                             // 0x7cea50
    auto& unit=*Unit::Require(L,1);
    ERuleBPUnitMovementType type{};
    auto* name=LuaArgument(L,2).ToString();
    LuaSetEnum(L,gpg::REF_MakeDynamic(&type),name ? name:"");
    ChangeMovement(unit,type);
    return 0;
}

int OccupyGround(lua_State* L) {                                              // 0x7cebb0
    auto& unit=*Unit::Require(L,1);
    if (LuaArgument(L,2).ToBoolean()) unit.AddPathBlocker();
    else unit.RemovePathBlocker();
    return 0;
}

int CreateNavigator(lua_State* L) {                                           // 0x7ced10
    auto& unit=*Unit::Require(L,1);
    // A changed movement type alone does not replace an existing controller.
    if (!unit.HasUnitMotion()) {
        InstallUnitMotion(unit,unit.mUnitVariable.mMovement);
        if (!unit.mNavigationAgent) RegisterUnitNavigation(unit);
    }
    return 0;
}

const LuaBinding methods[]={
    {"GetNavigator","GetNavigator() - get the navigator object of this unit",Invoke<GetNavigator>},
    {"GetVelocity","GetVelocity() -> x,y,z",Invoke<GetVelocity>},
    {"SetMotionType","Sets the motion type of the unit",Invoke<SetMotionType>},
    {"OccupyGround","OccupyGround(unit, flag)",Invoke<OccupyGround>},
    {"CreateNavigator","CreateNavigator(unit)",Invoke<CreateNavigator>},
};
} // namespace

UnitNavigationBindings::UnitNavigationBindings(LuaInitGroups& groups) {
    Unit::RegisterReflection();
    UNIT_RegisterEnums();
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Unit",&UnitMethods()));
}
} // namespace Moho
