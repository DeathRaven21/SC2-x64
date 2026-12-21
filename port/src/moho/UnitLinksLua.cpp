#include "UnitLinksLua.h"
#include "AiTransportImpl.h"
#include "AniLuaInternal.h"
#include "BoundsTree.h"
#include "EntityClass.h"
#include "Unit.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

int PushUnit(lua_State* L,Unit* unit) {
    if (!unit || !unit->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

int GetGuardedUnit(lua_State* L) {                                           // 0x7cfd20
    return PushUnit(L,Unit::Require(L,1)->GuardTarget());
}

int GetGuards(lua_State* L) {                                                // 0x7cfe80
    auto snapshot=Unit::Require(L,1)->mGuards;
    snapshot.ToLua(L).PushArgument(L);
    return 1;
}

int GetEscortedUnit(lua_State* L) {                                          // 0x7d0110
    return PushUnit(L,Unit::Require(L,1)->EscortTarget());
}

int GetEscorts(lua_State* L) {                                               // 0x7d0270
    auto snapshot=Unit::Require(L,1)->mEscorts;
    snapshot.ToLua(L).PushArgument(L);
    return 1;
}

int GetTransportFerryBeacon(lua_State* L) {                                  // 0x7d0500
    return PushUnit(L,Unit::Require(L,1)->FirstCommandUnit());
}

int HasValidTeleportDest(lua_State* L) {                                     // 0x7d0680
    auto* transport=Unit::Require(L,1)->mTransport;
    lua_pushboolean(L,transport && draw::CompareVectorBytes(transport->BeaconPosition(),{})!=0);
    return 1;
}

int GetTeleportBeacon(lua_State* L) {                                        // 0x7d0800
    auto* transport=dynamic_cast<CAiTransportImpl*>(Unit::Require(L,1)->mTransport);
    return PushUnit(L,transport ? transport->LinkedUnit():nullptr);
}

const LuaBinding methods[]={
    {"GetGuardedUnit","Unit:GetGuardedUnit()",Invoke<GetGuardedUnit>},
    {"GetGuards","Unit:GetGuards()",Invoke<GetGuards>},
    {"GetEscortedUnit","Unit:GetEscortedUnit()",Invoke<GetEscortedUnit>},
    {"GetEscorts","Unit:GetEscorts()",Invoke<GetEscorts>},
    {"GetTransportFerryBeacon","Unit:GetTransportFerryBeacon()",Invoke<GetTransportFerryBeacon>},
    {"HasValidTeleportDest","Unit:HasValidTeleportDest()",Invoke<HasValidTeleportDest>},
    {"GetTeleportBeacon","Unit:GetTeleportBeacon()",Invoke<GetTeleportBeacon>},
};
} // namespace

UnitLinksBindings::UnitLinksBindings(LuaInitGroups& groups) {
    Unit::RegisterReflection();
    for (auto& m:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,m,"Unit",&UnitMethods()));
}
} // namespace Moho
