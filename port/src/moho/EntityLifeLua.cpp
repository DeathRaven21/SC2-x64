#include "EntityLifeLua.h"
#include "AniLuaInternal.h"
#include "ArmyStats.h"
#include "CommandTaskActions.h"
#include "EntityClass.h"
#include "EntityKill.h"
#include "EntityLua.h"
#include "EntityRuntime.h"
#include "LuaDiagnostic.h"
#include "Prop.h"
#include "SimArmy.h"
#include "SimLog.h"
#include "Unit.h"
#include "UnitEnums.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

int Destroy(lua_State* L) {                                                    // 0x77ec00
    if (auto* e=RequireScriptObject<Entity>(L,1,true)) {
        SIM_Log(*e->mSim,"Entity:Destroy() called from script, id=0x%08x.\n",e->mConstant.mEntity.value);
        MarkDestroyed(*e);
    }
    // The original returns one existing argument from the top of the stack.
    return 1;
}

int BeenDestroyed(lua_State* L) {                                              // 0x77ed60
    auto* e=RequireScriptObject<Entity>(L,1,true);
    lua_pushboolean(L,!e || e->mUnknown1A1);
    return 1;
}

void RecordWeaponKill(Entity& owner,const char* relation,Entity& other) {
    if (!owner.mTrackWeaponStats || !owner.mArmy) return;
    if (auto* stats=owner.mArmy->GetStats()) {
        auto key="RealTimeStats_"+owner.StatsName()+relation+
                 std::to_string(int(other.ArmyIndex()))+"_"+other.GetBlueprintId();
        stats->Add(key.c_str(),1);
    }
}

int Kill(lua_State* L) {                                                       // 0x77eeb0
    auto* victim=Entity::Require(L,1);
    auto* source=lua_isnoneornil(L,2) ? nullptr:RequireScriptObject<Entity>(L,2,true);
    const char* arg=lua_tostring(L,3);
    std::string reason=arg ? arg:"";
    float overkill=LuaArgument(L,4).ToNumber();
    if (victim->mVariable.mUnknown115) return 0;
    ScopedWeakPtr<Entity> alive(victim),killer(source);
    // Objects without an army cannot be passed to the kill callback.
    Entity* by=source && source->mArmy ? source:nullptr;
    if (auto* unit=victim->AsUnit())
        RequireCommandActions(unit->mSim).Kill(*unit,by,reason.c_str(),overkill);
    else if (auto* prop=victim->AsProp())
        prop->Kill(by,reason.c_str(),overkill);
    else
        MarkKilled(*victim);

    if (!alive.Get() || !killer.Get()) return 0;
    auto* attacker=source->AsUnit();
    if (!attacker || !(victim->AsUnit() || victim->AsProjectile())) return 0;
    if (!victim->IsBeingBuilt() && !victim->HasCategory("BENIGN") && victim->mArmy!=source->mArmy) {
        if (auto& stats=attacker->mUnitConstant.mStats) stats->GetItem("KILLS")->Add(1);
    }
    RecordWeaponKill(*victim,"_KilledBy_Army",*source);
    RecordWeaponKill(*source,"_Kills_Army",*victim);
    return 0;
}

int IsUnitState(lua_State* L) {                                                // 0x7c4820
    auto* u=Unit::Require(L,1);
    EUnitState state{};
    auto* name=LuaArgument(L,2).ToString();
    LuaSetEnum(L,gpg::REF_MakeDynamic(&state),name ? name:"");
    lua_pushboolean(L,u->HasState(state));
    return 1;
}

int IsBeingBuilt(lua_State* L) {                                               // 0x7c4dc0
    auto* u=Unit::RequireLiveOrExpired(L,1);
    lua_pushboolean(L,u && u->IsBeingBuilt());
    return 1;
}

const LuaBinding methods[]={
    {"Destroy","Entity:Destroy()",Invoke<Destroy>},
    {"BeenDestroyed","Entity:BeenDestroyed()",Invoke<BeenDestroyed>},
    {"Kill","Entity:Kill(instigator,type,excessDamageRatio)",Invoke<Kill>},
};
const LuaBinding units[]={
    {"IsUnitState","IsUnitState(unit, stateName)",Invoke<IsUnitState>},
    {"IsBeingBuilt","Unit:IsBeingBuilt()",Invoke<IsBeingBuilt>},
};
} // namespace

EntityLifeBindings::EntityLifeBindings(LuaInitGroups& groups) {
    Unit::RegisterReflection();
    UNIT_RegisterEnums();
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Entity",&EntityMethods()));
    for (auto& method:units)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Unit",&UnitMethods()));
}
} // namespace Moho
