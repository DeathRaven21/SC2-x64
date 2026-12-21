#include "SkirmishSetupLua.h"
#include "AniLuaInternal.h"
#include "CommandPath.h"
#include "LuaTableInsert.h"
#include "NavigationGoal.h"
#include "Platoon.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimLuaContext.h"
#include "Unit.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

int GetPlatoonUnits(lua_State* L) {                                          // 0x84d740
    auto* platoon=CPlatoon::Require(L,1,true);
    if (!platoon) {
        lua_newtable(L);
        return 1;
    }
    if (platoon->mFlag12E) {
        platoon->mData.PushArgument(L);
        return 1;
    }
    auto members=platoon->Units();
    lua_createtable(L,int(members.mMembers.size()),0);
    platoon->mData=LuaObject(L,-1);
    for (auto* entity:members.mMembers) LuaTableInsert(L,static_cast<Unit*>(entity)->GetLuaObject());
    platoon->mFlag12E=true;
    return 1;
}

int SetArmyHandicap(lua_State* L) {                                          // 0x820790
    auto& army=RequireLuaArmy(RequireLuaSimulation(L),LuaArgument(L,1));
    auto& values=army.mVariable.mValues17C;
    float bonus=LuaArgument(L,2).ToNumber();
    if (values[0]!=0.f) values[1]+=bonus;
    return 0;
}

template<EPathMoveType type> int SourceAndDestPathable(lua_State* L) {       // 0x892f00, 0x8930d0
    auto cell=[&](int i) {
        return TruncatedCell({LuaArgument(L,i).ToNumber(),0.f,LuaArgument(L,i+1).ToNumber()});
    };
    auto from=cell(1),to=cell(3);
    lua_pushboolean(L,PathConnected(RequireLuaSimulation(L),type,from,to));
    return 1;
}

const LuaBinding globals[]={
    {"SetArmyHandicap","SetArmyHandicap(army, float) - sets an army handicap",Invoke<SetArmyHandicap>},
    {"SourceAndDestPathableAmphibious","SourceAndDestPathableAmphibious(startX, startZ, endX, endZ)",
        Invoke<SourceAndDestPathable<PMT_Land_Small_Water_Surface>>},
    {"SourceAndDestPathableLand","SourceAndDestPathableLand(startX, startZ, endX, endZ)",
        Invoke<SourceAndDestPathable<PMT_Land_Medium>>}
};
const LuaBinding units={"GetPlatoonUnits","platoon:GetPlatoonUnits()",Invoke<GetPlatoonUnits>};
} // namespace

SkirmishSetupLuaBindings::SkirmishSetupLuaBindings(LuaInitGroups& groups,Sim* sim)
    : mPlatoon(groups.sim,"moho.platoon_methods",PlatoonMethods(),"CPlatoon") { // 0x107ed80
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,units,"CPlatoon",&PlatoonMethods()));
    for (auto& fn:globals)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"<global>",nullptr,sim));
}
} // namespace Moho
