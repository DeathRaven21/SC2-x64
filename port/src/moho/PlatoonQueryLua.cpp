#include "PlatoonQueryLua.h"
#include "AiBrainLuaInternal.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishItem.h"
#include "AniLuaInternal.h"
#include "Platoon.h"
#include "SimConsole.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

int IsOpponentAIRunning(lua_State* L) {                                       // 0x84bef0
    auto* sim=CPlatoon::Require(L,1)->mArmy->GetSim();
    lua_pushboolean(L,sim && SIM_RunOpponentAI(*sim));
    return 1;
}
int GetPersonality(lua_State* L) {                                            // 0x84c060
    ai_lua::Push(L,CPlatoon::Require(L,1)->mArmy->GetBrain()->mPersonality);
    return 1;
}
int GetBrain(lua_State* L) {                                                  // 0x84c1c0
    ai_lua::Push(L,CPlatoon::Require(L,1)->mArmy->GetBrain());
    return 1;
}
int GetFactionIndex(lua_State* L) {                                           // 0x84c310
    auto* army=CPlatoon::Require(L,1)->mArmy;
    lua_pushnumber(L,float(int(unsigned(army->mVariable.mFaction)+1u)));
    return 1;
}

// Both setters leave the top input on the stack as the single result.
int UniquelyNamePlatoon(lua_State* L) {                                       // 0x84c460
    auto* group=CPlatoon::Require(L,1);
    if (lua_type(L,2)==LUA_TSTRING) group->mUniqueName=lua_tostring(L,2);
    return 1;
}
int GetPlatoonUniqueName(lua_State* L) {                                      // 0x84c630
    lua_pushstring(L,CPlatoon::Require(L,1)->mUniqueName.c_str());
    return 1;
}
int GetSkirmishItemName(lua_State* L) {                                       // 0x84c780
    auto* item=CPlatoon::Require(L,1)->mItem;
    lua_pushstring(L,item ? item->mName.c_str() : "");
    return 1;
}
int GetSkirmishBase(lua_State* L) {                                           // 0x84c8d0
    ai_lua::Push(L,CPlatoon::Require(L,1)->mSkirmishBase);
    return 1;
}
int GetSkirmishBaseName(lua_State* L) {                                       // 0x84ca20
    auto* base=CPlatoon::Require(L,1)->mSkirmishBase;
    lua_pushstring(L,base ? base->mState->mName.c_str() : "");
    return 1;
}
int GetAIPlan(lua_State* L) {                                                 // 0x84cb80
    lua_pushstring(L,CPlatoon::Require(L,1)->mArmy->GetBrain()->mCurrentPlan.c_str());
    return 1;
}
int SwitchAIPlan(lua_State* L) {                                              // 0x84cce0
    auto* group=CPlatoon::Require(L,1);
    if (lua_type(L,2)==LUA_TSTRING) group->SetAI(lua_tostring(L,2));
    return 1;
}

const LuaBinding methods[]={
    {"IsOpponentAIRunning","CPlatoon:IsOpponentAIRunning()",Invoke<IsOpponentAIRunning>},
    {"GetPersonality","CPlatoon:GetPersonality()",Invoke<GetPersonality>},
    {"GetBrain","CPlatoon:GetBrain()",Invoke<GetBrain>},
    {"GetFactionIndex","CPlatoon:GetFactionIndex()",Invoke<GetFactionIndex>},
    {"UniquelyNamePlatoon","CPlatoon:UniquelyNamePlatoon()",Invoke<UniquelyNamePlatoon>},
    {"GetPlatoonUniqueName","CPlatoon:GetPlatoonUniqueName()",Invoke<GetPlatoonUniqueName>},
    {"GetSkirmishItemName","CPlatoon:GetSkirmishItemName()",Invoke<GetSkirmishItemName>},
    {"GetSkirmishBase","CPlatoon:GetSkirmishBase()",Invoke<GetSkirmishBase>},
    {"GetSkirmishBaseName","CPlatoon:GetSkirmishBaseName()",Invoke<GetSkirmishBaseName>},
    {"GetAIPlan","CPlatoon:GetAIPlan()",Invoke<GetAIPlan>},
    {"SwitchAIPlan","CPlatoon:SwitchAIPlan()",Invoke<SwitchAIPlan>},
};
} // namespace

PlatoonQueryLuaBindings::PlatoonQueryLuaBindings(LuaInitGroups& groups) {
    for (auto& fn:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"CPlatoon",&PlatoonMethods()));
}
} // namespace Moho
