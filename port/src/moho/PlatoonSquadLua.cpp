#include "PlatoonSquadLua.h"
#include "AiBrainLuaInternal.h"
#include "AniLuaInternal.h"
#include "LuaDiagnostic.h"
#include "LuaVectors.h"
#include "Platoon.h"
#include "PlatoonTask.h"
#include "Unit.h"
#include "UnitEnums.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

ESquadClass ReadSquad(lua_State* L) {
    ESquadClass kind{};
    LuaSetEnum(L,gpg::REF_MakeDynamic(&kind),ai_lua::String(L,2));
    return kind;
}

int SetPlatoonTask(lua_State* L) {                                            // 0x84cea0
    auto* group=CPlatoon::Require(L,1);
    auto task=NoPlatoonTask;
    LuaSetEnum(L,gpg::REF_MakeDynamic(&task),ai_lua::String(L,2));
    group->SetTaskType(task);
    return 0;
}

int GetPlatoonPosition(lua_State* L) {                                        // 0x84d020
    auto members=CPlatoon::Require(L,1)->Units();
    if (members.mMembers.empty()) { lua_pushnil(L);return 1; }

    // The Lua query returns the mean of the combined set. The native
    // movement helper 0x843000 takes an extra step to select a nearby unit.
    gpg::Vector3 mean{};
    for (auto* member:members.mMembers) {
        auto& position=static_cast<Unit*>(member)->GetPosition();
        mean.x+=position.x;
        mean.y+=position.y;
        mean.z+=position.z;
    }
    float scale=1.f/float(members.mMembers.size());
    ai_lua::Push(L,SCR_VectorObject(L,gpg::Vector3{mean.x*scale,mean.y*scale,mean.z*scale}));
    return 1;
}
int GetSquadPosition(lua_State* L) {                                          // 0x84d320
    auto* group=CPlatoon::Require(L,1);
    if (auto* squad=group->GetSquad(ReadSquad(L))) {
        group->mArmy->GetBrain();
        ai_lua::Push(L,SCR_VectorObject(L,squad->Position()));
    } else lua_pushnil(L);
    return 1;
}
int GetSquadUnits(lua_State* L) {                                             // 0x84d540
    auto* group=CPlatoon::Require(L,1);
    if (auto* squad=group->GetSquad(ReadSquad(L)))
        ai_lua::Push(L,squad->ToLua(L));                                      // 0x84bd60
    else lua_pushnil(L);
    return 1;
}
int HasState(lua_State* L,int state) {
    auto* group=CPlatoon::Require(L,1);
    lua_pushboolean(L,group->HasUnitState(ReadSquad(L),state));
    return 1;
}
int IsAttacking(lua_State* L) { return HasState(L,UNITSTATE_Attacking); }        // 0x84f580
int IsMoving(lua_State* L) { return HasState(L,UNITSTATE_Moving); }              // 0x84f710
int IsPatrolling(lua_State* L) { return HasState(L,UNITSTATE_Patrolling); }      // 0x84f8a0
int IsFerrying(lua_State* L) { return HasState(L,UNITSTATE_Ferrying); }          // 0x84fa30

const LuaBinding methods[]={
    {"SetPlatoonTask","CPlatoon:SetPlatoonTask( <taskName> )",Invoke<SetPlatoonTask>},
    {"GetPlatoonPosition","CPlatoon:GetPlatoonPosition()",Invoke<GetPlatoonPosition>},
    {"GetSquadPosition","CPlatoon:GetSquadPosition()",Invoke<GetSquadPosition>},
    {"GetSquadUnits","CPlatoon:GetSquadUnits()",Invoke<GetSquadUnits>},
    {"IsAttacking","CPlatoon:IsAttacking()",Invoke<IsAttacking>},
    {"IsMoving","CPlatoon:IsMoving()",Invoke<IsMoving>},
    {"IsPatrolling","CPlatoon:IsPatrolling()",Invoke<IsPatrolling>},
    {"IsFerrying","CPlatoon:IsFerrying()",Invoke<IsFerrying>},
};
} // namespace

PlatoonSquadLuaBindings::PlatoonSquadLuaBindings(LuaInitGroups& groups) {
    AI_LUA_RegisterEnums();
    for (auto& fn:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"CPlatoon",&PlatoonMethods()));
}
} // namespace Moho
