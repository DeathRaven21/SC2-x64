#include "UnitTransferLua.h"
#include "AniLuaInternal.h"
#include "EntityAttach.h"
#include "EntityClass.h"
#include "SimArmy.h"
#include "SimLuaContext.h"
#include "Unit.h"
#include "UnitTransfer.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

template<bool UnitAttributes::*field>
int SetFlag(lua_State* L) {
    Unit::Require(L,1)->GetAttributes().*field=LuaArgument(L,2).ToBoolean();
    return 0;
}

int IsCapturable(lua_State* L) {
    lua_pushboolean(L,Unit::Require(L,1)->GetAttributes().mUnknownB5);
    return 1;
}

int GetArmyUnitCostTotal(lua_State* L) {
    lua_pushnumber(L,RequireLuaArmy(RequireLuaSimulation(L),{L,1}).UnitCapUsed());
    return 1;
}

int GetArmyUnitCap(lua_State* L) {
    lua_pushnumber(L,RequireLuaArmy(RequireLuaSimulation(L),{L,1}).UnitCap());
    return 1;
}

int SetArmyUnitCap(lua_State* L) {
    RequireLuaArmy(RequireLuaSimulation(L),{L,1}).SetUnitCap(LuaArgument(L,2).ToNumber());
    return 0;
}

int SetIgnoreArmyUnitCap(lua_State* L) {
    RequireLuaArmy(RequireLuaSimulation(L),{L,1}).SetIgnoreUnitCap(LuaArgument(L,2).ToBoolean());
    return 0;
}

bool CanTransfer(Unit& unit) {
    if (unit.IsBeingBuilt() || unit.IsDead() || unit.IsDestroyed() ||
        unit.HasCategory("COMMAND")) return false;
    for (const auto& link:EntityChildren(unit)) {
        auto* child=link.Get();
        if (child && child->AsUnit() && child->HasCategory("COMMAND")) return false;
    }
    return true;
}

int ChangeArmy(lua_State* L) {
    auto& sim=RequireLuaSimulation(L);
    auto* unit=Unit::Require(L,1);
    auto& army=RequireLuaArmy(sim,{L,2});
    auto* created=CanTransfer(*unit) ? ChangeUnitArmy(sim,unit,army):nullptr;
    // A transport unload can call us from a mission coroutine. The unit
    // table is rooted in the simulation VM, but the caller owns the result.
    if (!created || !created->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

const LuaBinding methods[]={
    {"SetReclaimable","Set if this unit can be reclaimed or not.",
        Invoke<SetFlag<&UnitAttributes::mUnknownB4>>},                         // 0x7c99f0
    {"SetCapturable","Set if this unit can be captured or not.",
        Invoke<SetFlag<&UnitAttributes::mUnknownB5>>},                         // 0x7c9b40
    {"IsCapturable","Returns if this unit can be captured or not",
        Invoke<IsCapturable>},                                                 // 0x7c9c90
    {"SetRepairable","Set if this unit can be repaired or not.",
        Invoke<SetFlag<&UnitAttributes::mUnknownB6>>},                         // 0x7c9df0
};
const LuaBinding globals[]={
    {"GetArmyUnitCostTotal","army",Invoke<GetArmyUnitCostTotal>},              // 0x81eee0
    {"GetArmyUnitCap","army",Invoke<GetArmyUnitCap>},                          // 0x81efc0
    {"SetArmyUnitCap","army, unitCap",Invoke<SetArmyUnitCap>},                 // 0x81f0a0
    {"SetIgnoreArmyUnitCap","army, flag",Invoke<SetIgnoreArmyUnitCap>},        // 0x81f1a0
    {"ChangeUnitArmy","ChangeUnitArmy(unit,armyIndex) Change a unit's army",
        Invoke<ChangeArmy>},                                                   // 0x8957f0
};
} // namespace

UnitTransferBindings::UnitTransferBindings(LuaInitGroups& groups,Sim* sim) {
    Unit::RegisterReflection();
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Unit",&UnitMethods()));
    for (auto& global:globals)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,global,"<global>",nullptr,sim));
}
} // namespace Moho
