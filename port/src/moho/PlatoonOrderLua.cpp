#include "PlatoonOrderLua.h"
#include "AniLuaInternal.h"
#include "CUnitCommand.h"
#include "CategoryLua.h"
#include "LuaVectors.h"
#include "Platoon.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <cstring>

namespace Moho {
namespace {
using ani_lua::Invoke;

int DisbandOnIdle(lua_State* L) {                                            // 0x852c80
    CPlatoon::Require(L,1)->mFlag12D=true;
    return 0;
}

int IsCommandsActive(lua_State* L) {                                         // 0x8545c0
    CPlatoon::Require(L,1);
    bool active=false;
    LuaArgument list(L,2);
    for (unsigned i=1;i<=list.Length();++i) {
        if (!list.RawGetI(int(i)).IsPresent()) throw LuaRuntimeError("Expected a command list");
        auto* command=RequireScriptObject<CUnitCommand>(L,-1,true);
        lua_pop(L,1);
        if (command) { active=true;break; }
    }
    lua_pushboolean(L,active);
    return 1;
}

int SetPlatoonFormationOverride(lua_State* L) {                              // 0x854840
    auto* group=CPlatoon::Require(L,1);
    auto* name=LuaArgument(L,2).ToString();
    group->mTextBC=name && _stricmp(name,"None") ? name:"";                    // 0x84bda0
    return 0;
}

int GetPlatoonLifetimeStats(lua_State* L) {                                  // 0x854a40
    auto* group=CPlatoon::Require(L,1,true);
    if (!group) { lua_pushnil(L);return 1; }
    lua_pushnumber(L,float(group->mValue104));
    lua_pushnumber(L,float(group->mValue108));
    lua_pushnumber(L,group->mValue10C);
    lua_pushnumber(L,group->mValue110);
    return 4;
}

int ResetPlatoonStats(lua_State* L) {                                        // 0x854c10
    if (auto* group=CPlatoon::Require(L,1,true)) group->Reset104();
    return 0;
}

int Measure(lua_State* L,bool threat,bool around) {
    auto* group=CPlatoon::Require(L,1,true);
    if (!group) { lua_pushnumber(L,0);return 1; }
    const char* kind=threat ? LuaArgument(L,2).ToString():nullptr;
    int index=threat ? 3:2;
    const auto& category=AsEntityCategory(LuaObject(L,index));
    gpg::Vector3 origin{};
    float radius2=0;
    if (around) {
        origin=SCR_ReadVector3(LuaObject(L,index+1));
        float radius=LuaArgument(L,index+2).ToNumber();
        radius2=radius*radius;
    }

    enum { Overall,Air,Surface,Economy } type=Overall;
    if (kind) {
        if (!_stricmp(kind,"Air")) type=Air;
        else if (!_stricmp(kind,"Surface")) type=Surface;
        else if (!_stricmp(kind,"Economy")) type=Economy;
    }
    int count=0;
    float total=0;
    auto units=group->Units();
    for (auto* member:units.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (!unit || unit->IsDead() || unit->IsDestroyed()) continue;
        if (around) {
            auto& p=unit->GetPosition();
            float x=origin.x-p.x,z=origin.z-p.z;
            if (x*x+z*z>radius2) continue;
        }
        auto* bp=unit->GetUnitBlueprint();
        if (!bp || !category.mSet.Contains(unsigned(bp->mBlueprintOrdinal))) continue;
        if (!threat) { ++count;continue; }
        // The Lua methods accumulate each component directly into a float.
        // CPlatoon::Threat uses a separate 16-bit accumulator.
        const auto& d=bp->mDefense;
        if (type==Overall || type==Air) total+=float(d.mAirThreatLevel);
        if (type==Overall || type==Surface) total+=float(d.mSurfaceThreatLevel);
        if (type==Overall || type==Economy) total+=float(d.mEconomyThreatLevel);
    }
    lua_pushnumber(L,threat ? total:float(count));
    return 1;
}

int CalculatePlatoonThreat(lua_State* L) { return Measure(L,true,false); }   // 0x854d50
int CalculatePlatoonThreatAroundPosition(lua_State* L) {                     // 0x855130
    return Measure(L,true,true);
}
int PlatoonCategoryCountAroundPosition(lua_State* L) {                       // 0x855650
    return Measure(L,false,true);
}
int PlatoonCategoryCount(lua_State* L) { return Measure(L,false,false); }     // 0x8559f0

const LuaBinding methods[]={
    {"DisbandOnIdle","CPlatoon:DisbandOnIdle()",Invoke<DisbandOnIdle>},
    {"IsCommandsActive","CPlatoon:IsCommandsActive()",Invoke<IsCommandsActive>},
    {"SetPlatoonFormationOverride","CPlatoon:SetPlatoonFormationOverride()",Invoke<SetPlatoonFormationOverride>},
    {"GetPlatoonLifetimeStats","CPlatoon:GetPlatoonLifetimeStats()",Invoke<GetPlatoonLifetimeStats>},
    {"ResetPlatoonStats","CPlatoon:ResetPlatoonStats()",Invoke<ResetPlatoonStats>},
    {"CalculatePlatoonThreat","CPlatoon:CalculatePlatoonThreat()",Invoke<CalculatePlatoonThreat>},
    {"CalculatePlatoonThreatAroundPosition","CPlatoon:CalculatePlatoonThreatAroundPosition()",Invoke<CalculatePlatoonThreatAroundPosition>},
    {"PlatoonCategoryCountAroundPosition","Count how many units fit the specified category around a position",Invoke<PlatoonCategoryCountAroundPosition>},
    {"PlatoonCategoryCount","Count how many units fit the specified category",Invoke<PlatoonCategoryCount>},
};
} // namespace

PlatoonOrderLuaBindings::PlatoonOrderLuaBindings(LuaInitGroups& groups) {
    CUnitCommand::RegisterReflection();
    for (auto& fn:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"CPlatoon",&PlatoonMethods()));
}
} // namespace Moho
