#include "AiBrainLuaInternal.h"
#include "ArmyStats.h"
#include "AiLuaEnums.h"
#include "LuaDiagnostic.h"
#include "CategoryLua.h"
#include "CommandLine.h"
#include "SimConsole.h"
#include "GameRules.h"
#include "UnitBlueprint.h"
#include "Unit.h"
#include "Platoon.h"
#include <climits>

namespace Moho {
LuaMetatableFactory& AiBrainMethods() {                                        // 0x63ab30, 0x639300
    static LuaMetatableFactory factory{LuaSaveSlot::Brain};
    return factory;
}

namespace ai_lua {
namespace {
int IsOpponentAIRunning(lua_State* L,CAiBrain& brain,AiBrainLuaHost& host) {    // 0x63dd80
    auto* sim=Army(brain).GetSim();
    lua_pushboolean(L,!host.Arguments().Find("/noai") && sim && SIM_RunOpponentAI(*sim));
    return 1;
}

int GetArmyIndex(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {               // 0x63df20
    lua_pushnumber(L,float(int(Army(brain).mConstant.mIndex+1u)));
    return 1;
}

int GetFactionIndex(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {            // 0x63e070
    lua_pushnumber(L,float(int(unsigned(Army(brain).mVariable.mFaction)+1u)));
    return 1;
}

// Neither setter pushes a result. Returning 1 yields the current top
// argument. Only SetVictoryCondition converts a number to a string first.
int SetCurrentPlan(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {             // 0x63e1c0
    if (lua_type(L,2)==LUA_TSTRING) brain.mCurrentPlan=lua_tostring(L,2);
    return 1;
}

int SetVictoryCondition(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {        // 0x63e390
    if (lua_isstring(L,2)) brain.SetVictoryCondition(lua_tostring(L,2));
    return 1;
}

int GetPersonality(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {             // 0x63e520
    Push(L,brain.mPersonality);
    return 1;
}

int SetCurrentEnemy(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {            // 0x63e670
    brain.mCurrentEnemy=lua_isnoneornil(L,2) ? nullptr : CAiBrain::Require(L,2)->mArmy;
    return 1;
}

int GetCurrentEnemy(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {            // 0x63e840
    Push(L,brain.mCurrentEnemy ? brain.mCurrentEnemy->GetBrain() : nullptr);
    return 1;
}

int GetUnitBlueprint(lua_State* L,CAiBrain& brain,AiBrainLuaHost&)      {       // 0x63e9b0
    if (!brain.mSim || !brain.mSim->mRules) throw LuaRuntimeError("simulation has no rules");
    auto* bp=brain.mSim->mRules->FindUnit(RResId(String(L,2)));
    if (bp) Push(L,bp->GetLuaObject(L));
    else lua_pushnil(L);
    return 1;
}

CArmyStats& Stats(CAiBrain& brain) {
    auto* stats=Army(brain).GetStats();
    if (!stats) throw LuaRuntimeError("army has no stats");
    return *stats;
}

int GetArmyStat(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {               // 0x63ebc0
    // Both 0x500b30 and 0x651bc0 check the exact same numeric tag. The
    // second (float) branch is unreachable. The numeric default selects
    // lookup and creation, but is discarded before populating the table.
    if (LuaArgument(L,3).IsNumber()) {
        const char* path=String(L,2);
        auto* item=Stats(brain).GetItem(path);
        if (!item || !PushStatTable(L,*item)) throw LuaRuntimeError("failed to build army stat table");
    }
    return 1;
}

enum class StatOp { Set,Add,Greater };
template<StatOp op> int ChangeStat(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {
    const char* path=String(L,2);
    LuaArgument arg(L,3);
    if (arg.IsNumber()) {
        int n=arg.ToInteger();
        auto& stats=Stats(brain);
        if constexpr (op==StatOp::Set) stats.Set(path,n);                     // 0x63ee90
        if constexpr (op==StatOp::Add) stats.Add(path,n);                     // 0x63f100
        if constexpr (op==StatOp::Greater) stats.SetGreaterOf(path,n);         // 0x63f370
    }
    return 0;
}

int GetBlueprintStat(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {          // 0x63f5e0
    const auto& category=AsEntityCategory(LuaObject(L,3));
    const char* path=String(L,2);
    lua_pushnumber(L,Stats(brain).GetBlueprintStat(path,category));
    return 1;
}

int GetCurrentUnits(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {           // 0x63f7a0
    const auto& category=AsEntityCategory(LuaObject(L,2));
    float n=Stats(brain).GetBlueprintStat("Units_Active",category);
    lua_pushnumber(L,float(n>=-0x1p31f && n<0x1p31f ? int(n) : INT_MIN));
    return 1;
}

int SetArmyStatsTrigger(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {        // 0x63fd10
    const char* path=String(L,2);
    const char* name=String(L,3);
    ETriggerOperator op{};
    LuaSetEnum(L,gpg::REF_MakeDynamic(&op),String(L,4));
    float threshold=LuaArgument(L,5).ToNumber();
    EntityCategory category;
    if (!lua_isnoneornil(L,6)) category=AsEntityCategory(LuaObject(L,6));
    auto& stats=Stats(brain);
    stats.EnsureTrigger(name);
    stats.AddTriggerCondition(name,path,op,threshold,category);
    return 0;
}

int RemoveArmyStatsTrigger(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {     // 0x6400c0
    String(L,2);
    Stats(brain).RemoveTrigger(String(L,3));
    return 0;
}

const LuaBinding triggerMethods[]{
    {"SetArmyStatsTrigger","Sets an army stat trigger",Method<SetArmyStatsTrigger>},
    {"RemoveArmyStatsTrigger","Remove an army stats trigger",Method<RemoveArmyStatsTrigger>}
};

const LuaBinding armyMethods[]{
    {"IsOpponentAIRunning","Returns true if opponent AI should be running",Method<IsOpponentAIRunning>},
    {"GetArmyIndex","Returns the ArmyIndex of the army represented by this brain",Method<GetArmyIndex>},
    {"GetFactionIndex","Returns the faction of the army represented by this brain",Method<GetFactionIndex>},
    {"SetCurrentPlan","Set the current plan for this brain to run",Method<SetCurrentPlan>},
    {"SetVictoryCondition","Set the current victory condition",Method<SetVictoryCondition>},
    {"GetPersonality","Return the personality for this brain to use",Method<GetPersonality>},
    {"SetCurrentEnemy","Set the current enemy for this brain to attack",Method<SetCurrentEnemy>},
    {"GetCurrentEnemy","Return this brain's current enemy",Method<GetCurrentEnemy>},
    {"GetUnitBlueprint","blueprint = brain:GetUnitBlueprint(bpName)",Method<GetUnitBlueprint>},
    {"GetArmyStat","brain:GetArmyStat(StatName,defaultValue)",Method<GetArmyStat>},
    {"SetArmyStat","SetArmyStat(statname,val)",Method<ChangeStat<StatOp::Set>>},
    {"AddArmyStat","AddArmyStat(statname,val)",Method<ChangeStat<StatOp::Add>>},
    {"SetGreaterOf","SetGreaterOf(statname,val)",Method<ChangeStat<StatOp::Greater>>},
    {"GetBlueprintStat","Return a blueprint stat filtered by category",Method<GetBlueprintStat>},
    {"GetCurrentUnits","Return how many units of the given categories exist",Method<GetCurrentUnits>}
};
} // namespace
} // namespace ai_lua

AiBrainLuaBindings::AiBrainLuaBindings(LuaInitGroups& groups,AiBrainLuaHost& host)
    : mClass(groups.sim,"moho.aibrain_methods",AiBrainMethods(),"CAiBrain") {  // 0x106ce60
    CAiBrain::RegisterReflection();
    AI_LUA_RegisterEnums();
    Unit::RegisterReflection();
    CPlatoon::RegisterReflection();
    auto add=[&](const auto& methods) {
        for (auto& f:methods)
            mMethods.push_back(std::make_unique<CScrLuaBinder>(groups.sim,f,"CAiBrain",&AiBrainMethods(),&host));
    };
    add(ai_lua::armyMethods);
    add(ai_lua::listUnits);
    add(ai_lua::triggerMethods);
    add(ai_lua::economyChanges);
    add(ai_lua::unitQueries);
    add(ai_lua::decideBuild);
    add(ai_lua::startPosition);
    add(ai_lua::creationQueries);
    add(ai_lua::placementQuery);
    add(ai_lua::buildStructure);
    add(ai_lua::builderQueries);
    add(ai_lua::productionQueries);
    add(ai_lua::buildUnit);
    add(ai_lua::engineerQuery);
    add(ai_lua::platoonQueries);
    add(ai_lua::platoonLifecycle);
    add(ai_lua::platoonUnits);
    add(ai_lua::areaQueries);
    add(ai_lua::attackQueries);
    add(ai_lua::pickAttack);
    add(ai_lua::economyQueries);
    add(ai_lua::strategyCreate);
    add(ai_lua::strategyCompleted);
    add(ai_lua::strategyVeterancy);
    add(ai_lua::strategyStartingBase);
    add(ai_lua::strategySettings);
    add(ai_lua::strategyBases);
    add(ai_lua::strategyConditions);
    add(ai_lua::strategyEvents);
    add(ai_lua::strategyResources);
    add(ai_lua::neuralMethods);
    add(ai_lua::threatQueries);
    add(ai_lua::noRush);
    add(ai_lua::researchMethods);
}
} // namespace Moho
