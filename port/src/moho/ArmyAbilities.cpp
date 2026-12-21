#include "SimArmy.h"
#include "AbilityBlueprint.h"
#include "ArmyCommand.h"
#include "GameRules.h"
#include "LuaTable.h"
#include "LuaTableInsert.h"
#include "LuaUtility.h"
#include "Sim.h"
#include "Unit.h"

namespace Moho {
namespace {
struct RestoreTop {
    lua_State* state;
    int top=lua_gettop(state);
    ~RestoreTop() { lua_settop(state,top); }
};
std::string Text(const LuaObject& field) {
    auto* state=field.State();
    RestoreTop restore{state};
    if (!field.Push() || lua_type(state,-1)!=LUA_TSTRING) return {};
    return lua_tostring(state,-1); // The original constructs from a C string.
}
} // namespace

UnitSet SimArmy::CollectUnits() const {
    UnitSet out;
    for (auto& set:mUnitSets)
        for (auto* member:set.mMembers)
            if (member) out.Insert(static_cast<Unit*>(member));               // 0x817b00
    return out;
}

ArmyAbilityInfo* SimArmy::FindAbilitySlot(const std::string& slot) {
    for (auto& item:mVariable.mAbilities)
        if (item.mName==slot) return &item;
    return nullptr;
}

void SimArmy::AddAbility(const std::string& slot,const LuaObject& settings) {
    auto* existing=FindAbilitySlot(slot);
    auto field=LuaRawField(settings,"Blueprint");
    if (field.Type()!=LUA_TSTRING) return;
    if (existing) {
        // The duplicate path reads the name again but does not update the slot.
        Text(LuaRawField(settings,"Blueprint"));
        return;
    }
    auto* sim=GetSim();
    if (!sim || !sim->mRules) return;
    auto* bp=sim->mRules->FindAbility(RResId(Text(field).c_str()));
    if (!bp) return;
    ArmyAbilityInfo item(*bp,slot,settings);
    auto& slots=mVariable.mAbilities;
    slots.InsertRange(slots.end(),&item,&item+1);                             // 0x8113c0
}

void SimArmy::ActivateAbility(const SArmyCommand& cmd) {
    auto field=LuaRawField(cmd.mData,"AbilitySlot");
    if (field.Type()!=LUA_TSTRING) return;
    auto slot=Text(field);
    auto* info=FindAbilitySlot(slot);
    auto* bp=info ? info->mBlueprint : nullptr;
    if (!bp || bp->mScriptModule.empty()) return;
    auto* sim=GetSim();
    auto* L=sim ? sim->mLua : nullptr;
    if (!L) throw std::logic_error("army ability needs a simulation Lua state");
    RestoreTop restore{L};
    lua_newtable(L);
    int list=lua_gettop(L);
    auto units=CollectUnits();
    // A custom table.insert can remove a unit later in the snapshot.
    std::vector<ScopedWeakPtr<Unit>> live;
    for (auto* member:units.mMembers) live.emplace_back(static_cast<Unit*>(member));
    for (auto& ref:live)
        if (auto* unit=ref.Get()) LuaTableInsert(L,unit->GetLuaObject());
    auto module=LuaImport(L,bp->mScriptModule.c_str());
    if (!module.Push() || !lua_istable(L,-1)) throw LuaRuntimeError("invalid army ability module");
    lua_pushliteral(L,"OnAbility");
    lua_rawget(L,-2);

    // The original does not ask CanActivate or test mEnabled. Resolve the
    // slot again after each script call in case the vector grew.
    info=FindAbilitySlot(slot);
    if (!info || info->mBlueprint!=bp) return;
    info->Activate(sim->mTick);
    auto blueprint=bp->GetLuaObject(L);
    lua_pushvalue(L,list);
    if (!blueprint.PushArgument(L).State()) lua_pushnil(L);
    lua_pushliteral(L,"activate");
    if (lua_pcall(L,3,0,0)) {                                                 // 0x6b8180
        auto* error=lua_tostring(L,-1);
        throw LuaRuntimeError(error ? error:"");
    }
    info=FindAbilitySlot(slot);
    if (info && info->mBlueprint==bp) info->ResetTimers();
}
} // namespace Moho
