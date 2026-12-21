#include "AiBrainLuaInternal.h"
#include "GameRules.h"
#include "LuaTableInsert.h"
#include "Unit.h"
#include <climits>
#include <cmath>

namespace Moho {
Unit* CAiBrain::FindFactory(const char* name,std::vector<Unit*> candidates) const {
    if (!mSim || !mSim->mRules) return nullptr;
    auto& rules=*mSim->mRules;
    auto* bp=rules.FindUnit(RResId(name));
    if (!bp) return nullptr;
    if (candidates.empty() && mArmy) {
        const auto& mobile=rules.LookupCategory("MOBILE");
        auto factories=mArmy->CollectUnits(rules.LookupCategory("FACTORY")-mobile);
        for (auto* entity:factories.mMembers)
            candidates.push_back(static_cast<Unit*>(entity));
    }
    // Unlike GetAvailableFactories this also accepts idle units lacking a
    // builder interface. BuildUnit checks the actual builder on issue.
    for (auto* unit:candidates) {
        if (!unit || unit->IsDead() || unit->IsDestroyed() || unit->IsBeingBuilt() ||
            unit->IsMovingOrBuilding()) continue;
        if (unit->CanBuild(*bp)) return unit;
    }
    return nullptr;
}

namespace ai_lua {
namespace {
int CanBuildPlatoon(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {
    auto fail=[L] { lua_pushnil(L); return 1; };
    if (!lua_istable(L,2)) return fail();
    std::vector<Unit*> candidates;
    if (lua_istable(L,3)) {
        for (unsigned i=1;i<=LuaLength(L,3);++i) {
            lua_rawgeti(L,3,int(i));
            auto* unit=Unit::RequireLiveOrExpired(L,-1);
            lua_pop(L,1);
            if (unit) candidates.push_back(unit);
        }
        if (candidates.empty()) return fail();
    }
    std::vector<Unit*> chosen;
    const unsigned count=LuaLength(L,2);
    for (unsigned i=1;i<=count;++i) {
        lua_rawgeti(L,2,int(i));
        if (lua_istable(L,-1)) {
            lua_rawgeti(L,-1,1);
            auto* unit=brain.FindFactory(String(L,-1),candidates);
            lua_pop(L,1);
            if (!unit) return fail();
            chosen.push_back(unit);
        }
        lua_pop(L,1);
    }
    lua_createtable(L,int(chosen.size()),0);
    int index=1;
    for (auto* unit:chosen) LuaTableInsert(L,unit->GetLuaObject(),index++);
    return 1;
}

int BuildPlatoon(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {
    if (!lua_istable(L,2) || !lua_istable(L,3)) return 0;
    const unsigned count=LuaLength(L,2),builders=LuaLength(L,3);
    const float scale=LuaArgument(L,4).ToNumber();
    unsigned next=1;
    for (unsigned i=1;i<=count;++i) {
        if (next>builders) next=1;
        lua_rawgeti(L,2,int(i));
        if (lua_istable(L,-1)) {
            const int row=lua_gettop(L);
            lua_rawgeti(L,row,1);
            lua_rawgeti(L,row,3);
            // FILD multiplies the full signed quantity by the scale. The
            // product is stored as a float before rounding toward -infinity.
            float quantity=std::floor(float(double(LuaArgument(L,-1).ToInteger())*scale));
            int n=quantity>=-0x1p31f && quantity<0x1p31f ? int(quantity):INT_MIN;
            lua_pop(L,1);
            lua_rawgeti(L,3,int(next++));
            auto* builder=Unit::Require(L,-1);
            lua_pop(L,1);
            brain.BuildUnit(*builder,String(L,-1),n);
            lua_pop(L,1);
        }
        lua_pop(L,1);
    }
    return 0;
}
} // namespace

const LuaBinding productionQueries[]{
    {"CanBuildPlatoon","brain:CanBuildPlatoon()",Method<CanBuildPlatoon>},
    {"BuildPlatoon","brain:BuildPlatoon()",Method<BuildPlatoon>}
};
} // namespace ai_lua
} // namespace Moho
