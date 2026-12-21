#include "ArmySetupLua.h"
#include "AniLuaInternal.h"
#include "CAiBrain.h"
#include "CategoryLua.h"
#include "CategoryMap.h"
#include "CommandLine.h"
#include "EntityDB.h"
#include "GameColors.h"
#include "GameRules.h"
#include "LuaDiagnostic.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimConsole.h"
#include "gpg/Str.h"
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

int ArmyGetHandicap(lua_State* L) {                                          // 0x81ebe0
    const auto& values=Army(L).mVariable.mValues17C;
    lua_pushnumber(L,values[0]!=0.f ? values[1]:0.f);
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

int SetIgnorePlayableRect(lua_State* L) {                                    // 0x81f290
    auto& army=Army(L);
    army.mVariable.mUnknown10C=LuaArgument(L,2).ToBoolean();                   // 0x80b860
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

// Both setters truncate into a signed 64-bit temporary, then store its low 32 bits.
int ArmyIndexArgument(lua_State* L,int index=2) {
    float x=LuaArgument(L,index).ToNumber();
    if (!(x>=-0x1p63f && x<0x1p63f)) return 0;
    auto bits=unsigned(static_cast<long long>(x));
    return bits<=0x7fffffffu ? int(bits):-1-int(~bits);
}

int SetArmyColorIndex(lua_State* L) {                                        // 0x81fe30
    auto& v=Army(L).mVariable;
    int index=ArmyIndexArgument(L);
    auto& colors=GetGameColors();
    auto primary=colors.Primary(index,v.mFaction);
    auto secondary=colors.Secondary(index,v.mFaction);
    v.mPlayerColor=primary;
    v.mPlayerColor2=secondary;
    v.mArmyColor=colors.Icon(index,v.mFaction);
    return 0;
}
int SetArmyFactionIndex(lua_State* L) {                                      // 0x81ff90
    auto& v=Army(L).mVariable;
    v.mFaction=ArmyIndexArgument(L);
    return 0;
}

int SetArmyAIPersonality(lua_State* L) {                                      // 0x8200a0
    auto& v=Army(L).mVariable;
    auto* name=LuaArgument(L,2).ToString();
    if (name && *name) v.mPersonality=name;
    return 0;
}

unsigned ReadRGB(lua_State* L,int first) {
    auto channel=[&](int slot) {
        return unsigned(ArmyIndexArgument(L,slot))&255u;
    };
    return 0xff000000u|(channel(first)<<16)|(channel(first+1)<<8)|channel(first+2);
}

int SetArmyColor(lua_State* L) {                                              // 0x8201e0
    auto& v=Army(L).mVariable;
    const int n=lua_gettop(L);
    if (n<=4) {
        // Even numeric arguments use the string conversion at this arity.
        auto read=[&](int index) {
            auto* text=LuaArgument(L,index).ToString();
            if (!text) throw LuaRuntimeError("Missing army color");
            return unsigned(gpg::STR_Xtoi(text));
        };
        auto primary=read(2),secondary=read(3),icon=read(4);
        v.mPlayerColor=primary;
        v.mPlayerColor2=secondary;
        v.mArmyColor=icon;
    } else {
        v.mArmyColor=n==10 ? ReadRGB(L,8):~0u;
        v.mPlayerColor2=n>=7 ? ReadRGB(L,5):~0u;
        v.mPlayerColor=ReadRGB(L,2);
    }
    return 0;
}

int SetArmyShowScore(lua_State* L) {                                          // 0x8208c0
    auto& v=Army(L).mVariable;
    v.mUnknown10F=LuaArgument(L,2).ToBoolean();
    return 0;
}

int SetUIBuildRestrictions(lua_State* L) {                                    // 0x8209a0
    auto& army=Army(L);
    LuaObject value(L,2);
    army.RestrictAvailableUnits(AsEntityCategory(value));
    return 0;
}

int UnlockAllResearch(lua_State* L) {                                         // 0x820cd0
    Army(L).UnlockAllResearch();
    return 0;
}

int UnlockAllUnitsNoResearch(lua_State* L) {                                   // 0x820d90
    Army(L).UnlockAllUnitsNoResearch();
    return 0;
}

int RestrictEscapePods(lua_State* L) {                                        // 0x820e50
    Army(L).mVariable.mUnknown10E=true;
    return 0;
}

int OkayToMessWithArmy(lua_State* L) {                                        // 0x820f10
    auto& army=Army(L);
    auto& v=army.mVariable;
    auto* sim=army.GetSim();
    bool allowed=false;
    if (!v.mUnknown160 && sim) {
        unsigned source=sim->mConsole.mSender;
        allowed=(source!=0xff && v.mSetC0.Contains(source)) || SIM_CheckCheats(*sim);
    }
    lua_pushboolean(L,allowed);
    return 1;
}

int ArmySetIgnoreWaterBuildCap(lua_State* L) {                                // 0x821460
    auto& v=Army(L).mVariable;
    v.mUnknown10D=LuaArgument(L,2).ToBoolean();
    return 0;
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
    {"ArmyGetHandicap","army",Invoke<ArmyGetHandicap>},
    {"SetArmyEconomy","army, mass, energy, research",Invoke<SetArmyEconomy>},
    {"SetIgnorePlayableRect","army, flag",Invoke<SetIgnorePlayableRect>},
    {"CreateInitialArmyUnit","CreateInitialArmyUnit(armyName, initialUnitName",Invoke<CreateInitialArmyUnit>},
    {"SetAlliance","SetAlliance(army1,army2,<Neutral|Enemy|Ally>",Invoke<SetAlliance<true>>},
    {"SetAllianceOneWay","SetAllianceOneWay(army1,army2,<Neutral|Enemy|Ally>",Invoke<SetAlliance<false>>},
    {"SetAlliedVictory","SetAlliedVictory(army,bool)",Invoke<SetAlliedVictory>},
    {"IsAlly","IsAlly(army1,army2)",Invoke<IsRelation<ALLIANCE_Ally>>},       // 0x81f9f0
    {"IsEnemy","IsEnemy(army1,army2)",Invoke<IsRelation<ALLIANCE_Enemy>>},    // 0x81fb10
    {"IsNeutral","IsNeutral(army1,army2)",Invoke<IsRelation<ALLIANCE_Neutral>>}, // 0x81fc30
    {"ArmyIsCivilian","ArmyIsCivilian(army)",Invoke<ArmyIsCivilian>},
    {"SetArmyColorIndex","SetArmyColorIndex(army,index)",Invoke<SetArmyColorIndex>},
    {"SetArmyFactionIndex","SetArmyFactionIndex(army,index)",Invoke<SetArmyFactionIndex>},
    {"SetArmyAIPersonality","SetArmyAIPersonality(army,personality)",Invoke<SetArmyAIPersonality>},
    {"SetArmyColor","SetArmyColor(army, primary, secondary, icon) or SetArmyColor(army,r,g,b) or SetArmyColor(army,r,g,b,r,g,b,r,g,b)",Invoke<SetArmyColor>},
    {"SetArmyShowScore","SetArmyColor(army, bool) - determines if the user should be able to see the army score",Invoke<SetArmyShowScore>},
    {"SetUIBuildRestrictions","SetUIBuildRestrictions(army,category) - Add a category to the restricted list",Invoke<SetUIBuildRestrictions>},
    {"AddBuildRestriction","AddBuildRestriction(army,category) - Add a category to the restricted list",
     Invoke<Restrict<true>>},
    {"RemoveBuildRestriction","RemoveBuildRestriction(army,category) - Remove a category from the restricted list",
     Invoke<Restrict<false>>},
    {"UnlockAllResearch","UnlockAllResearch(army) - Add a category to the restricted list",Invoke<UnlockAllResearch>},
    {"UnlockAllUnitsNoResearch","UnlockAllUnitsNoResearch(army) - Add a category to the restricted list",Invoke<UnlockAllUnitsNoResearch>},
    {"RestrictEscapePods","RestrictEscapePods(army) - Restrict Escape Pod use",Invoke<RestrictEscapePods>},
    {"OkayToMessWithArmy","Return true if the current command source is authorized to mess with the given army.  Or if cheats are enabled.",Invoke<OkayToMessWithArmy>},
    {"ArmySetIgnoreWaterBuildCap","ArmySetIgnoreWaterBuildCap(army, bool) -- Sets whether an army can always build on water or not.",Invoke<ArmySetIgnoreWaterBuildCap>},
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
