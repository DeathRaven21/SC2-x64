#include "UnitNavigationLua.h"
#include "AiNavigator.h"
#include "AniLuaInternal.h"
#include "BoundsReflect.h"
#include "BuildOccupancy.h"
#include "EntityClass.h"
#include "LuaVectors.h"
#include "Sim.h"
#include "UnitLuaCast.h"
#include "LuaDiagnostic.h"
#include "Unit.h"
#include "UnitComponents.h"
#include "UnitEnums.h"
#include "UnitNavigation.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

int PathResult(lua_State* L,bool ok,const gpg::Vector3& point) {
    lua_pushboolean(L,ok);
    SCR_VectorObject(L,point).PushArgument(L);
    return 2;
}

int CanPathTo(lua_State* L) {                                                 // 0x7cdc40
    auto& unit=*Unit::Require(L,1);
    LuaObject goal(L,2);
    auto* target=FindScriptUnit(goal);
    auto p=target ? target->GetPosition():SCR_ReadVector3(goal);
    // Only the destination footprint is tested. Bit 0 ignores land obstacles.
    auto fp=*unit.GetFootprint();
    fp.mFlags|=1;
    const bool ok=unit.mSim->mOccupancy->CenterLayers({p.x,p.z},fp)!=0;
    return PathResult(L,ok,ok ? InvalidVector3f():unit.GetPosition());
}

int CanPathToRect(lua_State* L) {                                             // 0x7ce130
    Unit::Require(L,1);
    // The retail callback reads both corners and discards the rounded bounds.
    SCR_ReadVector3(LuaObject(L,2));
    SCR_ReadVector3(LuaObject(L,3));
    return PathResult(L,true,InvalidVector3f());
}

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
    {"CanPathTo","See if the unit can path to the goal",Invoke<CanPathTo>},
    {"CanPathToRect","See if the unit can path to the goal rectangle",Invoke<CanPathToRect>},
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
