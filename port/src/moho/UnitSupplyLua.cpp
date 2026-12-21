#include "UnitSupplyLua.h"
#include "AniLuaInternal.h"
#include "EntityClass.h"
#include "GameRules.h"
#include "LuaBindings.h"
#include "ResourceId.h"
#include "Sim.h"
#include "SimLuaContext.h"
#include "Unit.h"
#include "UnitMotion.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

int CanBuild(lua_State* L) {                                                // 0x7d4ba0
    auto& sim=RequireLuaSimulation(L);
    auto& unit=*Unit::Require(L,1);
    const char* name=LuaArgument(L,2).ToString();
    auto* target=name && sim.mRules ? sim.mRules->FindUnit(RResId(name)):nullptr;
    lua_pushboolean(L,target && unit.CanBuild(*target));
    return 1;
}

float& FuelUseTime(Unit& unit) {
    if (!unit.mUnitMotion) throw LuaRuntimeError("Unit has no motion controller");
    return unit.mUnitMotion->mFuelUseTime;
}

int GetFuelUseTime(lua_State* L) {                                          // 0x7d4f40
    lua_pushnumber(L,gpg::LoadX87(FuelUseTime(*Unit::Require(L,1))));
    return 1;
}

int SetFuelUseTime(lua_State* L) {                                          // 0x7d5080
    auto& unit=*Unit::Require(L,1);
    FuelUseTime(unit)=LuaArgument(L,2).ToNumber();
    return 0;
}

int GetFuelRatio(lua_State* L) {                                            // 0x7d51f0
    lua_pushnumber(L,gpg::LoadX87(Unit::Require(L,1)->mUnitVariable.mUnknown2C[0]));
    return 1;
}

int SetFuelRatio(lua_State* L) {                                            // 0x7d5330
    auto& unit=*Unit::Require(L,1);
    unit.mUnitVariable.mUnknown2C[0]=LuaArgument(L,2).ToNumber();
    return 0;
}

const LuaBinding methods[]={
    {"CanBuild","CanBuild(self, blueprint",Invoke<CanBuild>},
    {"GetFuelUseTime","Get the fuel use time",Invoke<GetFuelUseTime>},
    {"SetFuelUseTime","Set the fuel use time",Invoke<SetFuelUseTime>},
    {"GetFuelRatio","Get the fuel ratio",Invoke<GetFuelRatio>},
    {"SetFuelRatio","Set the fuel ratio",Invoke<SetFuelRatio>},
};
} // namespace

UnitSupplyBindings::UnitSupplyBindings(LuaInitGroups& groups,Sim* sim) {
    Unit::RegisterReflection();
    for (auto& m:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,m,"Unit",&UnitMethods(),sim));
}
} // namespace Moho
