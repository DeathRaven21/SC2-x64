#include "ArmySetupLua.h"
#include "AniLuaInternal.h"
#include "CAiBrain.h"
#include "CategoryLua.h"
#include "CategoryMap.h"
#include "CommandLine.h"
#include "EntityDB.h"
#include "GameRules.h"
#include "LuaDiagnostic.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimEconomy.h"
#include "SimLuaContext.h"
#include "SimSpawn.h"
#include "Unit.h"
#include "UnitBlueprint.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

SimArmy& Army(lua_State* L,int slot=1) {
    return RequireLuaArmy(RequireLuaSimulation(L),LuaArgument(L,slot));
}

int ShouldCreateInitialArmyUnits(lua_State* L) {                             // 0x81e310
    auto* args=static_cast<CommandLine*>(LuaBindingContext(L));
    lua_pushboolean(L,!args || !args->Find("/noinitialunits"));
    return 1;
}

int SetArmyEconomy(lua_State* L) {                                            // 0x81ecd0
    auto* economy=Army(L).GetEconomy();
    if (!economy) throw LuaRuntimeError("Army has no economy");
    // Each argument contributes separately to income for this tick.
    economy->Give({0,LuaArgument(L,2).ToNumber(),0},false);
    economy->Give({LuaArgument(L,3).ToNumber(),0,0},false);
    economy->Give({0,0,LuaArgument(L,4).ToNumber()},false);
    return 0;
}

int CreateInitialArmyUnit(lua_State* L) {                                     // 0x81f380
    auto& sim=RequireLuaSimulation(L);
    auto& army=Army(L);
    auto start=army.GetStartPosition();
    const char* name=LuaArgument(L,2).ToString();
    auto* bp=name && sim.mRules ? sim.mRules->FindUnit(RResId(name)):nullptr;
    if (!bp || !sim.mSpawn) throw LuaRuntimeError("Invalid starting unit or missing spawn service");
    VTransform pose{{1,0,0,0},{start.x,0,start.y}};
    // This goes straight to the constructor, bypassing normal cap admission.
    auto* unit=sim.mSpawn->ConstructUnit(SUnitCreationData(army,*bp,pose));
    if (!unit || !unit->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

template<bool both> int SetAlliance(lua_State* L) {                          // 0x81f650, 0x81f7b0
    auto& a=Army(L);
    auto& b=Army(L,2);
    EAlliance kind{};
    auto* name=LuaArgument(L,3).ToString();
    if (!name) throw LuaRuntimeError("Expected an alliance name");
    LuaSetEnum(L,gpg::REF_MakeDynamic(&kind),name);
    a.SetAlliance(b.mConstant.mIndex,kind);
    if constexpr (both) b.SetAlliance(a.mConstant.mIndex,kind);
    return 0;
}

int SetAlliedVictory(lua_State* L) {                                          // 0x81f900
    auto* brain=Army(L).GetBrain();
    bool value=LuaArgument(L,2).ToBoolean();
    if (!brain || !brain->Table().PushArgument(L).IsPresent())
        throw LuaRuntimeError("Army has no brain");
    lua_pushboolean(L,value);
    lua_setfield(L,-2,"RequestingAlliedVictory");
    lua_pop(L,1);
    return 0;
}

template<EAlliance kind> int IsRelation(lua_State* L) {
    auto& first=Army(L);
    auto index=Army(L,2).mConstant.mIndex;
    if constexpr (kind==ALLIANCE_Ally) lua_pushboolean(L,first.IsAlly(index));
    if constexpr (kind==ALLIANCE_Enemy) lua_pushboolean(L,first.IsEnemy(index));
    if constexpr (kind==ALLIANCE_Neutral) lua_pushboolean(L,first.IsNeutral(index));
    return 1;
}

int ArmyIsCivilian(lua_State* L) {                                            // 0x81fd50
    lua_pushboolean(L,Army(L).mConstant.mCivilian);
    return 1;
}

template<bool add> int Restrict(lua_State* L) {                               // 0x820ab0, 0x820bc0
    auto& army=Army(L);
    LuaObject value(L,2);
    auto& category=AsEntityCategory(value);
    if constexpr (add) army.AddBuildRestriction(category);
    else army.RemoveBuildRestriction(category);
    return 0;
}

const LuaBinding initial={"ShouldCreateInitialArmyUnits","",Invoke<ShouldCreateInitialArmyUnits>};
const LuaBinding globals[]={
    {"SetArmyEconomy","army, mass, energy, research",Invoke<SetArmyEconomy>},
    {"CreateInitialArmyUnit","CreateInitialArmyUnit(armyName, initialUnitName",Invoke<CreateInitialArmyUnit>},
    {"SetAlliance","SetAlliance(army1,army2,<Neutral|Enemy|Ally>",Invoke<SetAlliance<true>>},
    {"SetAllianceOneWay","SetAllianceOneWay(army1,army2,<Neutral|Enemy|Ally>",Invoke<SetAlliance<false>>},
    {"SetAlliedVictory","SetAlliedVictory(army,bool)",Invoke<SetAlliedVictory>},
    {"IsAlly","IsAlly(army1,army2)",Invoke<IsRelation<ALLIANCE_Ally>>},       // 0x81f9f0
    {"IsEnemy","IsEnemy(army1,army2)",Invoke<IsRelation<ALLIANCE_Enemy>>},    // 0x81fb10
    {"IsNeutral","IsNeutral(army1,army2)",Invoke<IsRelation<ALLIANCE_Neutral>>}, // 0x81fc30
    {"ArmyIsCivilian","ArmyIsCivilian(army)",Invoke<ArmyIsCivilian>},
    {"AddBuildRestriction","AddBuildRestriction(army,category) - Add a category to the restricted list",
     Invoke<Restrict<true>>},
    {"RemoveBuildRestriction","RemoveBuildRestriction(army,category) - Remove a category from the restricted list",
     Invoke<Restrict<false>>},
};

void NotifyUnits(SimArmy& army) {
    auto* sim=army.GetSim();
    if (!sim || !sim->mEntities) return;
    for (auto& entry:sim->mEntities->ArmyRange(army.mConstant.mIndex)) {
        auto* unit=entry.second ? entry.second->AsUnit():nullptr;
        if (!unit) break;
        unit->mVariable.mUnknown116=true;
    }
}
} // namespace

// The second category is the army's allowed build set. Restricting a
// category subtracts it. Lifting a restriction merges the ordinals back.
void SimArmy::AddBuildRestriction(const EntityCategory& category) {            // 0x80bb60
    mVariable.mCategories[1]-=category;
    NotifyUnits(*this);
}
void SimArmy::RemoveBuildRestriction(const EntityCategory& category) {         // 0x80bbc0
    MergeCategory(mVariable.mCategories[1],category);
    NotifyUnits(*this);
}

ArmySetupLuaBindings::ArmySetupLuaBindings(LuaInitGroups& groups,CommandLine* args,Sim* sim) {
    SIM_RegisterEnums();
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,initial,"<global>",nullptr,args));
    for (auto& fn:globals)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"<global>",nullptr,sim));
}
} // namespace Moho
