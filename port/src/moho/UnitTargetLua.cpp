#include "UnitTargetLua.h"
#include "AiReconDB.h"
#include "AiTransport.h"
#include "AniLuaInternal.h"
#include "EntityClass.h"
#include "ReconBlip.h"
#include "SimArmy.h"
#include "SimLuaContext.h"
#include "Unit.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

int GetBlip(lua_State* L) {                                                 // 0x7d5a00
    auto* unit=Unit::Require(L,1);
    auto& army=RequireLuaArmy(RequireLuaSimulation(L),LuaArgument(L,2));
    auto* db=army.GetRecon();
    auto* blip=db ? db->FindBlip(unit):nullptr;
    if (!blip || !blip->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

int TransportHasSpaceFor(lua_State* L) {                                    // 0x7d5ba0
    auto* unit=Unit::Require(L,1);
    auto* target=Unit::Require(L,2);
    auto* carrier=unit->mTransport;
    lua_pushboolean(L,carrier && carrier->CanLoad(target->GetUnitBlueprint()));
    return 1;
}

template<bool add>
int Storage(lua_State* L) {                                                 // 0x7d5da0, 0x7d5fa0
    auto* unit=Unit::Require(L,1);
    auto* target=Unit::Require(L,2);
    auto* carrier=unit->mTransport;
    auto* bp=target->GetUnitBlueprint();
    bool available=carrier && bp && carrier->CanStore(*bp);
    if constexpr (add) {
        if (available) unit->mTransport->AddToStorage(*target);
    }
    lua_pushboolean(L,available);
    return 1;
}

const LuaBinding methods[]={
    {"GetBlip","blip = GetBlip(armyIndex) - returns a blip (if any) that the given army has for the unit",Invoke<GetBlip>},
    {"TransportHasSpaceFor","TransportHasSpaceFor(self,target)",Invoke<TransportHasSpaceFor>},
    {"TransportHasAvailableStorage","unit:TransportHasAvailableStorage(target)",Invoke<Storage<false>>},
    {"TransportAddUnitToStorage","unit:TransportAddUnitToStorage(target)",Invoke<Storage<true>>},
};
} // namespace

UnitTargetBindings::UnitTargetBindings(LuaInitGroups& groups,Sim* sim) {
    Unit::RegisterReflection();
    for (auto& m:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,m,"Unit",&UnitMethods(),sim));
}
} // namespace Moho
