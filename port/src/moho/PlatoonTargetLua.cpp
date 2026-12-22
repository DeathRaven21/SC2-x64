#include "PlatoonTargetLua.h"
#include "AiBrainLuaInternal.h"
#include "AniLuaInternal.h"
#include "CategoryLua.h"
#include "LuaDiagnostic.h"
#include "PlatoonTarget.h"
#include "Unit.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

ESquadClass Squad(lua_State* L) {
    ESquadClass kind{};
    LuaSetEnum(L,gpg::REF_MakeDynamic(&kind),ai_lua::String(L,2));
    return kind;
}

int Find(lua_State* L,PlatoonTargetMetric metric,bool fromBase=false) {
    auto* group=CPlatoon::Require(L,1);
    auto kind=Squad(L);
    EAlliance side{};
    LuaSetEnum(L,gpg::REF_MakeDynamic(&side),ai_lua::String(L,3));
    bool attack=LuaArgument(L,4).ToBoolean();
    auto& category=AsEntityCategory(LuaObject(L,5));
    Unit* target=nullptr;
    if (fromBase) {
        auto* brain=group->mArmy ? group->mArmy->GetBrain():nullptr;
        if (brain) target=SelectReconTarget(*group,kind,category,metric,side,attack,brain->BasePosition(),-1.f);
    } else {
        target=SelectReconTarget(*group,kind,category,metric,side,attack);
    }
    ai_lua::Push(L,target);
    return 1;
}

int FindClosestUnit(lua_State* L) {                                          // 0x850100
    return Find(L,PlatoonTargetMetric::Nearest);
}
int FindClosestUnitToBase(lua_State* L) {                                    // 0x850320
    return Find(L,PlatoonTargetMetric::Nearest,true);
}
int FindFurthestUnit(lua_State* L) {                                         // 0x850570
    return Find(L,PlatoonTargetMetric::Farthest);
}
int FindHighestValueUnit(lua_State* L) {                                     // 0x8507a0
    return Find(L,PlatoonTargetMetric::HighestCost);
}
int CanAttackTarget(lua_State* L) {                                          // 0x8509d0
    auto* group=CPlatoon::Require(L,1);
    auto* squad=group->GetSquad(Squad(L));
    if (!squad) return 0;
    lua_pushboolean(L,squad->CanAttack(*Unit::Require(L,3)));
    return 1;
}

const LuaBinding methods[]={
    {"FindClosestUnit","CPlatoon:FindClosestUnit()",Invoke<FindClosestUnit>},
    {"FindClosestUnitToBase","CPlatoon:FindClosestUnitToBase()",Invoke<FindClosestUnitToBase>},
    {"FindFurthestUnit","CPlatoon:FindFurthestUnit()",Invoke<FindFurthestUnit>},
    {"FindHighestValueUnit","CPlatoon:FindHighestValueUnit()",Invoke<FindHighestValueUnit>},
    {"CanAttackTarget","CPlatoon:CanAttackTarget()",Invoke<CanAttackTarget>},
};
} // namespace

PlatoonTargetLuaBindings::PlatoonTargetLuaBindings(LuaInitGroups& groups) {
    AI_LUA_RegisterEnums();
    for (auto& fn:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"CPlatoon",&PlatoonMethods()));
}
} // namespace Moho
