#include "AiBrainLuaInternal.h"
#include "AiSkirmishStrategicManager.h"
#include "LuaDiagnostic.h"
#include "LuaVectors.h"
#include "GameRules.h"
#include "SkirmishBlueprint.h"
#include "Unit.h"
#include <climits>

namespace Moho::ai_lua {
namespace {
AiSkirmishStrategicManager& Strategy(CAiBrain& brain) {
    auto* manager=brain.GetStrategicManager();
    if (!manager) throw LuaRuntimeError("AI brain has no strategic manager");
    return *manager;
}

int StrategicManagerUnitComplete(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) { // 0x648220
    auto* unit=Unit::Require(L,2);
    Strategy(brain).UnitCompleted(*unit);
    return 0;
}

int SkirmishUnitVeterancyIncrease(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) { // 0x6483e0
    auto* unit=Unit::Require(L,2);
    if (auto* manager=brain.GetStrategicManager()) manager->OnUnitVeterancy(*unit);
    return 0;
}

int StrategicManagerPickStartingBase(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) { // 0x6485a0
    // The base name argument is converted but does not influence the choice.
    LuaArgument(L,2).ToString();
    lua_pushstring(L,Strategy(brain).PickStartingBase());
    return 1;
}

// The next three setters leave the stack intact and return its top argument.
int StrategicManagerSetDifficultyLevel(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) { // 0x6486f0
    float v=LuaArgument(L,2).ToNumber();
    Strategy(brain).mDifficulty=v>=-0x1p31f && v<0x1p31f ? int(v):INT_MIN;
    return 1;
}
int StrategicManagerSetTargPref(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) { // 0x648860
    ESkirmishTargPref value{};
    LuaSetEnum(L,gpg::REF_MakeDynamic(&value),String(L,2));
    Strategy(brain).mTargetPreference=value;
    return 1;
}
int StrategicManagerSetNeedRadar(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) { // 0x6489d0
    Strategy(brain).mNeedRadar=LuaArgument(L,2).ToBoolean();
    return 1;
}
int GetStrategicArchetypeBlueprint(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) { // 0x648b20
    Push(L,Strategy(brain).mArchetype->GetLuaObject(L));
    return 1;
}
int PrintResourceData(lua_State*,CAiBrain& brain,AiBrainLuaHost&) {              // 0x648cc0
    Strategy(brain).PrintResourceData();
    return 0;
}

int AddSkirmishBase(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {            // 0x648e10
    std::string name=String(L,2);
    auto center=SCR_ReadVector3(LuaObject(L,3));
    auto radius=LuaArgument(L,4).ToNumber();
    Push(L,Strategy(brain).AddBase(name,center,radius));
    return 1;
}
int GetSkirmishBase(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {            // 0x6490d0
    Push(L,Strategy(brain).FindBase(String(L,2)));
    return 1;
}

int StartSkirmishConditions(lua_State*,CAiBrain& brain,AiBrainLuaHost&) {       // 0x6492a0
    brain.StartSkirmishConditions();
    return 0;
}

int AddAllSkirmishEvents(lua_State* L,CAiBrain& brain,AiBrainLuaHost& host) {   // 0x6493d0
    auto* sim=host.Simulation(L,brain);
    auto* catalog=sim && sim->mRules ? sim->mRules->SkirmishResponses():nullptr;
    if (!catalog) throw LuaRuntimeError("missing skirmish response catalog");
    const auto snapshot=*catalog;
    for (auto& entry:snapshot) {
        if (!entry.second) throw LuaRuntimeError("missing skirmish response blueprint");
        Strategy(brain).mEvents->Add(*entry.second);
    }
    return 0;
}

struct ResourceKeys {
    ESkirmishResourceType storage{};
    EEconResource resource{};
    explicit ResourceKeys(lua_State* L) {
        LuaSetEnum(L,gpg::REF_MakeDynamic(&storage),String(L,2));
        LuaSetEnum(L,gpg::REF_MakeDynamic(&resource),String(L,3));
    }
};
int AddResourceManagerType(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {       // 0x6495a0
    ResourceKeys keys(L);
    float percent=LuaArgument(L,4).ToNumber();
    float cap=LuaArgument(L,5).ToNumber();
    if (keys.storage!=ESKIRMISHRES_All)
        Strategy(brain).mResources->AddType(keys.storage,keys.resource,percent,cap);
    return 0;
}
int SetResourceCap(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {              // 0x6497d0
    ResourceKeys keys(L);
    float cap=LuaArgument(L,4).ToNumber();
    Strategy(brain).mResources->SetCap(keys.storage,keys.resource,cap);
    return 0;
}
int SetUseAlternateBehaviors(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {   // 0x6499b0
    Strategy(brain).mUseAlternateBehaviors=LuaArgument(L,2).ToBoolean();
    return 0;
}
} // namespace

const LuaBinding strategyCompleted[]{
    {"StrategicManagerUnitComplete","CAiBrain:StrategicManagerUnitComplete(Unit)",Method<StrategicManagerUnitComplete>}
};
const LuaBinding strategyVeterancy[]{
    {"SkirmishUnitVeterancyIncrease","CAiBrain:SkirmishUnitVeterancyIncrease(Unit)",Method<SkirmishUnitVeterancyIncrease>}
};
const LuaBinding strategyStartingBase[]{
    {"StrategicManagerPickStartingBase","CAiBrain:StrategicManagerPickStartingBase(baseName)",Method<StrategicManagerPickStartingBase>}
};
const LuaBinding strategySettings[]{
    {"StrategicManagerSetDifficultyLevel","CAiBrain:StrategicManagerSetDifficultyLevel(level)",Method<StrategicManagerSetDifficultyLevel>},
    {"StrategicManagerSetTargPref","CAiBrain:StrategicManagerSetDifficultyLevel(level)",Method<StrategicManagerSetTargPref>},
    {"StrategicManagerSetNeedRadar","CAiBrain:StrategicManagerSetNeedRadar(bool)",Method<StrategicManagerSetNeedRadar>},
    {"GetStrategicArchetypeBlueprint","blueprint = brain:GetStrategicArchetypeBlueprint()",Method<GetStrategicArchetypeBlueprint>},
    {"PrintResourceData","CAiBrain:PrintResourceData()",Method<PrintResourceData>}
};
const LuaBinding strategyBases[]{
    {"AddSkirmishBase","CAiBrain:AddSkirmishBase(baseName)",Method<AddSkirmishBase>},
    {"GetSkirmishBase","CAiBrain:GetSkirmishBase(baseName)",Method<GetSkirmishBase>}
};
const LuaBinding strategyConditions[]{
    {"StartSkirmishConditions","CAiBrain:StartSkirmishConditions()",Method<StartSkirmishConditions>}
};
const LuaBinding strategyEvents[]{
    {"AddAllSkirmishEvents","CAiBrain:AddAllSkirmishEvents()",Method<AddAllSkirmishEvents>}
};
const LuaBinding strategyResources[]{
    {"AddResourceManagerType","CAiBrain:AddResourceManagerType(storageType, resourceType, percent, cap) - Adds a resource type to be monitored by base",Method<AddResourceManagerType>},
    {"SetResourceCap","CAiBrain:SetResourceCap(storageType, resourceType, cap) - Adds a resource cap for base",Method<SetResourceCap>},
    {"SetUseAlternateBehaviors","CAiBrain:SetUseAlternateBehaviors(bool)",Method<SetUseAlternateBehaviors>}
};
} // namespace Moho::ai_lua
