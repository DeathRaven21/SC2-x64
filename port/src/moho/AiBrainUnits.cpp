#include "AiBrainLuaInternal.h"
#include "CategoryLua.h"
#include "EntityDB.h"
#include "GameRules.h"
#include "Unit.h"
#include "LuaTableInsert.h"
#include "UnitBlueprint.h"
#include <cstring>

namespace Moho::ai_lua {
namespace {
int GetListOfUnits(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {             // 0x63f950
    const auto& category=AsEntityCategory(LuaObject(L,2));
    bool idle=LuaArgument(L,3).ToBoolean();
    bool built=lua_gettop(L)<4 || LuaArgument(L,4).ToBoolean();
    auto units=Army(brain).CollectUnits(category);
    // At 0x63fb1c the destination passed to 0x630920 is the very same
    // sorted set. Re-inserting an existing unit leaves all entries intact,
    // including units which did not pass the checks.
    for (auto* entity:units.mMembers) {
        auto* u=static_cast<Unit*>(entity);
        if (u && !u->IsDead() && !u->IsDestroyed() && (!u->IsBeingBuilt() || !built)
              && (!idle || u->IsIdle())) units.Insert(u);
    }
    lua_createtable(L,int(units.mMembers.size()),0);
    for (auto* entity:units.mMembers) LuaTableInsert(L,static_cast<Unit*>(entity)->GetLuaObject());
    return 1;
}

int FindUnit(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {                   // 0x640b90
    const auto& category=AsEntityCategory(LuaObject(L,2));
    bool idle=LuaArgument(L,3).ToBoolean();
    auto units=Army(brain).CollectUnits(category);
    for (auto* entity:units.mMembers) {
        auto* u=static_cast<Unit*>(entity);
        if (u && !u->IsDead() && !u->IsDestroyed() && !u->IsBeingBuilt() &&
            (!idle || u->IsIdle())) {
            Push(L,u->GetLuaObject());
            return 1;
        }
    }
    lua_pushnil(L);
    return 1;
}

int FindUpgradeBP(lua_State* L,CAiBrain&,AiBrainLuaHost&) {                    // 0x640e00
    const char* name=String(L,2);
    unsigned count=lua_istable(L,3) ? LuaLength(L,3) : 0;
    for (unsigned i=1;i<=count;++i) {
        lua_rawgeti(L,3,int(i));
        if (lua_istable(L,-1)) {
            lua_rawgeti(L,-1,1);
            bool match=!_stricmp(name,String(L,-1));
            lua_pop(L,1);
            if (match) {
                lua_rawgeti(L,-1,2);
                lua_pushstring(L,lua_tostring(L,-1));
                return 1;
            }
        }
        lua_pop(L,1);
    }
    lua_pushnil(L);
    return 1;
}

int FindUnitToUpgrade(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {         // 0x6411a0
    unsigned count=lua_istable(L,2) ? LuaLength(L,2) : 0;
    for (unsigned i=1;i<=count;++i) {
        lua_rawgeti(L,2,int(i));
        if (lua_istable(L,-1)) {
            if (!brain.mSim || !brain.mSim->mRules) throw LuaRuntimeError("simulation has no rules");
            auto find=[&](int index) {
                lua_rawgeti(L,-1,index);
                auto* bp=brain.mSim->mRules->FindUnit(RResId(String(L,-1)));
                lua_pop(L,1);
                return bp;
            };
            auto* source=find(1);
            auto* target=find(2);
            if (source && target && brain.mArmy) {
                auto* sim=brain.mArmy->GetSim();                              // 0x7b13f0
                if (!sim || !sim->mEntities) throw LuaRuntimeError("army has no entity index");
                for (auto& entry:sim->mEntities->ArmyRange(brain.mArmy->mConstant.mIndex)) {
                    auto* unit=entry.second->AsUnit();
                    if (!unit || unit->IsDead() || unit->IsBeingBuilt() || !unit->IsIdle()) continue;
                    // This search does not test the destroyed flag.
                    auto* bp=unit->GetUnitBlueprint();
                    if (!bp || _stricmp(bp->mBlueprintId.c_str(),source->mBlueprintId.c_str())) continue;
                    Push(L,unit->GetLuaObject());
                    lua_pushstring(L,target->mBlueprintId.c_str());
                    return 2;
                }
            }
        }
        lua_pop(L,1);
    }
    lua_pushnil(L);
    lua_pushnil(L);
    return 2;
}

int GetArmyStartPos(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {           // 0x641cc0
    const auto pos=Army(brain).GetStartPosition();
    lua_pushnumber(L,pos.x);
    lua_pushnumber(L,pos.y);
    return 2;
}
int GetNoRushTicks(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {            // 0x64b630
    lua_pushnumber(L,float(Army(brain).GetNoRushTicks()));
    return 1;
}
} // namespace

const LuaBinding listUnits[]{
    {"GetListOfUnits","brain:GetListOfUnits(entityCategory, needToBeIdle, requireBuilt)",Method<GetListOfUnits>}
};
const LuaBinding unitQueries[]{
    {"FindUnit","brain:FindUnit(unitCategory, needToBeIdle) -- Return an unit that matches the unit name (can specify idle or not)",Method<FindUnit>},
    {"FindUpgradeBP","brain:FindUpgradeBP(unitName, upgradeList) -- Return an upgrade blueprint for the unit passed in",Method<FindUpgradeBP>},
    {"FindUnitToUpgrade","brain:FindUnitToUpgrade(upgradeList) -- Return a unit and it's upgrade blueprint",Method<FindUnitToUpgrade>}
};
const LuaBinding startPosition[]{
    {"GetArmyStartPos","brain:GetArmyStartPos()",Method<GetArmyStartPos>}
};
const LuaBinding noRush[]{
    {"GetNoRushTicks","CAiBrain:GetNoRushTicks()",Method<GetNoRushTicks>}
};
} // namespace Moho::ai_lua
