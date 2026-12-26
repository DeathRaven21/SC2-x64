#include "ReconBlipLua.h"
#include "AniLuaInternal.h"
#include "EntityBlueprint.h"
#include "EntityLua.h"
#include "ReconBlip.h"
#include "SimArmy.h"
#include "SimLuaContext.h"
#include "UnitReferences.h"

namespace Moho {
namespace {
LuaMetatableFactory& BlipMethods() {                                         // 0x6876f0, 0x106f4e0
    static LuaMetatableFactory methods{LuaSaveSlot::Blip};
    return methods;
}

ReconBlip& Blip(lua_State* L) {                                              // 0x686cb0
    return *ani_lua::Require<ReconBlip>(L);
}

int Blueprint(lua_State* L) {                                                // 0x67faf0
    auto* bp=Blip(L).mConstant.mBlueprint;
    bp->GetLuaObject(L).PushArgument(L);
    return 1;
}

int Source(lua_State* L) {                                                   // 0x67fc90
    auto* unit=Blip(L).mSource.Get();
    if (!unit || !unit->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

template<unsigned bit>
int Flag(lua_State* L) {
    auto& blip=Blip(L);
    // The army identifier selects the army, whose own zero-based index
    // selects the contact record. Visibility has a separate byte at +0.
    auto& army=RequireLuaArmy(RequireLuaSimulation(L),{L,2});
    auto flags=blip.mPerArmy[army.mConstant.mIndex].mFlags;
    lua_pushboolean(L,(flags>>bit)&1);
    return 1;
}

using ani_lua::Invoke;
const LuaBinding methods[]={
    {"GetBlueprint","blueprint = ReconBlip:GetBlueprint()",Invoke<Blueprint>}, // 0x67fa80
    {"GetSource","unit = ReconBlip:GetSource()",Invoke<Source>},              // 0x67fc20
    {"IsSeenEver","bool = ReconBlip:IsSeenEver()",Invoke<Flag<4>>},          // 0x67fdf0
    {"IsSeenNow","bool = ReconBlip:IsSeenNow()",Invoke<Flag<3>>},            // 0x67ff90
    {"IsMaybeDead","bool = ReconBlip:IsMaybeDead()",Invoke<Flag<6>>},        // 0x680130
    {"IsOnOmni","bool = ReconBlip:IsOnOmni()",Invoke<Flag<2>>},              // 0x6802d0
    {"IsOnSonar","bool = ReconBlip:IsOnSonar()",Invoke<Flag<1>>},            // 0x680470
    {"IsOnRadar","bool = ReconBlip:IsOnRadar()",Invoke<Flag<0>>},            // 0x680610
    {"IsKnownFake","bool = ReconBlip:IsKnownFake()",Invoke<Flag<5>>},        // 0x6807b0
};
} // namespace

ReconBlipBindings::ReconBlipBindings(LuaInitGroups& groups,Sim* sim)
    : mClass(groups.sim,"moho.blip_methods",BlipMethods(),"ReconBlip"),       // 0x106f1d0
      mBase(groups.sim,BlipMethods(),EntityMethods(),"ReconBlip","derived from Entity") {
    UNIT_RegisterReferences();
    for (const auto& method:methods)                                          // 0x106f3c0..0x106f440
        mMethods.emplace_back(std::make_unique<CScrLuaBinder>(
            groups.sim,method,"ReconBlip",&BlipMethods(),sim));
}
} // namespace Moho
