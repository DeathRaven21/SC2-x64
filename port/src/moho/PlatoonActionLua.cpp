#include "PlatoonActionLua.h"
#include "AniLuaInternal.h"
#include "CategoryLua.h"
#include "LuaVectors.h"
#include "PlatoonCargo.h"
#include "PlatoonLuaInternal.h"
#include "PlatoonTeleport.h"
#include "Unit.h"

namespace Moho {
namespace {
using ani_lua::Invoke;
using platoon_lua::OptionalSquad;
using platoon_lua::PushCommands;

int Stop(lua_State* L) {                                                     // 0x850c30
    auto* group=CPlatoon::Require(L,1);
    StopPlatoon(*group,OptionalSquad(L,2));
    return 0;
}

int AttackTarget(lua_State* L) {                                             // 0x850db0
    auto* group=CPlatoon::Require(L,1);
    auto* target=Entity::Require(L,2);
    return PushCommands(L,AttackPlatoon(*group,*target,OptionalSquad(L,3)));
}

int MoveToTarget(lua_State* L) {                                             // 0x8510d0
    auto* group=CPlatoon::Require(L,1);
    auto* target=Entity::Require(L,2);
    bool transports=LuaArgument(L,3).ToBoolean();
    return PushCommands(L,MovePlatoonToTarget(*group,*target,transports,OptionalSquad(L,4)));
}

int MoveToLocation(lua_State* L) {                                           // 0x851430
    auto* group=CPlatoon::Require(L,1);
    auto goal=SCR_ReadVector3(LuaObject(L,2));
    bool transports=LuaArgument(L,3).ToBoolean();
    return PushCommands(L,MovePlatoon(*group,goal,false,transports,OptionalSquad(L,4),true));
}

int AggressiveMoveToLocation(lua_State* L) {                                 // 0x851780
    auto* group=CPlatoon::Require(L,1);
    auto goal=SCR_ReadVector3(LuaObject(L,2));
    OptionalSquad(L,3); // The script validates the name, then orders every squad.
    return PushCommands(L,AggressiveMovePlatoon(*group,goal));
}

int FerryToLocation(lua_State* L) {                                          // 0x851aa0
    auto* group=CPlatoon::Require(L,1);
    auto goal=SCR_ReadVector3(LuaObject(L,2));
    return PushCommands(L,FerryPlatoon(*group,goal));
}

int LoadUnits(lua_State* L) {                                                // 0x851d70
    auto* group=CPlatoon::Require(L,1);
    auto& category=AsEntityCategory(LuaObject(L,2));
    return PushCommands(L,LoadPlatoonTransports(*group,category));
}

int UnloadUnitsAtLocation(lua_State* L) {                                    // 0x851ff0
    auto* group=CPlatoon::Require(L,1);
    auto& category=AsEntityCategory(LuaObject(L,2));
    auto goal=SCR_ReadVector3(LuaObject(L,3));
    return PushCommands(L,UnloadPlatoon(*group,category,goal));
}

int UnloadAllAtLocation(lua_State* L) {                                      // 0x852300
    auto* group=CPlatoon::Require(L,1);
    auto goal=SCR_ReadVector3(LuaObject(L,2));
    return PushCommands(L,UnloadAllPlatoon(*group,goal));
}

int GuardTarget(lua_State* L) {                                              // 0x8525d0
    auto* group=CPlatoon::Require(L,1);
    auto* target=Unit::Require(L,2);
    return PushCommands(L,GuardPlatoon(*group,*target,OptionalSquad(L,3)));
}

int Patrol(lua_State* L) {                                                   // 0x8528f0
    auto* group=CPlatoon::Require(L,1);
    auto goal=SCR_ReadVector3(LuaObject(L,2));
    OptionalSquad(L,3);
    PatrolPlatoon(*group,goal);
    return 0;
}

int Destroy(lua_State* L) {                                                  // 0x852b00
    if (auto* group=CPlatoon::Require(L,1,true)) IssuePlatoonSelfDestruct(*group,OptionalSquad(L,2));
    return 0;
}

const LuaBinding methods[]={
    {"Stop","CPlatoon:Stop()",Invoke<Stop>},
    {"AttackTarget","CPlatoon:AttackTarget()",Invoke<AttackTarget>},
    {"MoveToTarget","CPlatoon:MoveToTarget()",Invoke<MoveToTarget>},
    {"MoveToLocation","CPlatoon:MoveToLocation()",Invoke<MoveToLocation>},
    {"AggressiveMoveToLocation","CPlatoon:AggressiveMoveToLocation()",Invoke<AggressiveMoveToLocation>},
    {"FerryToLocation","CPlatoon:FerryToLocation()",Invoke<FerryToLocation>},
    {"LoadUnits","CPlatoon:LoadUnits()",Invoke<LoadUnits>},
    {"UnloadUnitsAtLocation","CPlatoon:UnloadUnitsAtLocation()",Invoke<UnloadUnitsAtLocation>},
    {"UnloadAllAtLocation","CPlatoon:UnloadAllAtLocation()",Invoke<UnloadAllAtLocation>},
    {"GuardTarget","CPlatoon:GuardTarget()",Invoke<GuardTarget>},
    {"Patrol","CPlatoon:Patrol()",Invoke<Patrol>},
    {"Destroy","CPlatoon:Destroy()",Invoke<Destroy>},
};
} // namespace

PlatoonActionLuaBindings::PlatoonActionLuaBindings(LuaInitGroups& groups) {
    AI_LUA_RegisterEnums();
    for (auto& fn:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"CPlatoon",&PlatoonMethods()));
}
} // namespace Moho
