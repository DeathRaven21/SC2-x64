#include "AiBaseLua.h"
#include "AiBrainLuaInternal.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishStrategicManager.h"
#include "GameRules.h"
#include "SimLuaContext.h"
#include "SkirmishBlueprint.h"
#include "AiSkirmishResourceManager.h"
#include "AiSkirmishTypes.h"
#include "AniLuaInternal.h"
#include "LuaDiagnostic.h"
#include "LuaVectors.h"
#include "ScriptObjectCast.h"
#include "Unit.h"
#include "gpg/Log.h"

namespace Moho {
namespace {
using ani_lua::Invoke;
AiSkirmishBase& Base(lua_State* L) {                                          // 0x924bc0
    return *RequireScriptObject<AiSkirmishBase>(L,1);
}

int GetPosition(lua_State* L) {                                              // 0x920200
    SCR_VectorObject(L,Base(L).mPosition).PushArgument(L);
    return 1;
}

int AddUnit(lua_State* L) {                                                   // 0x9203c0
    auto& base=Base(L);
    auto* unit=Unit::Require(L,2);
    base.UnitCompleted(*unit);
    return 0;
}

int UseBlueprint(lua_State* L) {                                             // 0x920580
    auto& base=Base(L);
    auto* name=ai_lua::String(L,2);
    gpg::LOG_Printf("*AI DEBUG: Using Skirmish Base Name = %s",name);
    base.ApplyTemplate(name,LuaArgument(L,3).ToBoolean());
    return 0;
}

RRuleGameRules& Rules(lua_State* L) {
    auto* rules=RequireLuaSimulation(L).mRules;
    if (!rules) throw LuaRuntimeError("Simulation has no game rules");
    return *rules;
}

int AddAllItems(lua_State* L) {                                              // 0x9206f0
    auto& base=Base(L);
    auto& rules=Rules(L);
    auto append=[&](const auto* catalog) {
        if (!catalog) return;
        // Each catalog is copied immediately before its pass. This path
        // bypasses the difficulty and item group filters in ApplyTemplate.
        auto items=*catalog;
        for (auto& entry:items) if (entry.second) base.AddItem(*entry.second);
    };
    append(rules.SkirmishEngineers());
    append(rules.SkirmishFactories());
    append(rules.SkirmishForms());
    return 0;
}

int AddItem(lua_State* L) {                                                  // 0x920a00
    auto& base=Base(L);
    auto& rules=Rules(L);
    auto* name=ai_lua::String(L,2);
    // All three lookups happen even on an engineer match.
    RAiSkirmishItemBlueprint* item=rules.FindSkirmishEngineer(RResId(name));
    auto* factory=rules.FindSkirmishFactory(RResId(name));
    auto* form=rules.FindSkirmishForm(RResId(name));
    if (!item) item=factory;
    if (!item) item=form;
    if (item) base.AddItem(*item);
    else gpg::LOG_Printf("Could not find SkirmishItemBlueprint to add named - %s",name);
    return 0;
}

int AddResourceType(lua_State* L) {                                          // 0x920cc0
    auto& base=Base(L);
    ESkirmishResourceType storage{};
    EEconResource resource{};
    LuaSetEnum(L,gpg::REF_MakeDynamic(&storage),ai_lua::String(L,2));
    LuaSetEnum(L,gpg::REF_MakeDynamic(&resource),ai_lua::String(L,3));
    float percent=LuaArgument(L,4).ToNumber();
    float cap=LuaArgument(L,5).ToNumber();
    if (storage!=ESKIRMISHRES_All) {
        if (!base.mResources) throw LuaRuntimeError("Skirmish base has no resource manager");
        base.mResources->AddType(storage,resource,percent,cap);
    }
    return 0;
}

int SetResourceCap(lua_State* L) {                                          // 0x920ef0
    auto& base=Base(L);
    ESkirmishResourceType storage{};
    EEconResource resource{};
    LuaSetEnum(L,gpg::REF_MakeDynamic(&storage),ai_lua::String(L,2));
    LuaSetEnum(L,gpg::REF_MakeDynamic(&resource),ai_lua::String(L,3));
    float cap=LuaArgument(L,4).ToNumber();
    if (!base.mResources) throw LuaRuntimeError("Skirmish base has no resource manager");
    base.mResources->SetCap(storage,resource,cap);
    return 0;
}

int RequestExcessEconomy(lua_State* L) {                                    // 0x9210c0
    auto& base=Base(L);
    auto* brain=base.mState ? base.mState->mBrain : nullptr;
    auto* manager=brain ? brain->GetStrategicManager() : nullptr;
    if (!manager) throw LuaRuntimeError("Skirmish base has no strategic manager");
    manager->GiveRemainder(&base);
    return 0;
}

const LuaBinding methods[]={
    {"GetPosition","base:GetPosition() - get the position",Invoke<GetPosition>},
    {"AddUnit","base:AddUnit(engineer) - Adds engineer to the base",Invoke<AddUnit>},
    {"UseSkirmishBaseBlueprint","base:UseSkirmishBaseBlueprint(blueprintName, useStartupItem)",
        Invoke<UseBlueprint>},
    {"AddAllSkirmishItems","base:AddAllSkirmishItems",Invoke<AddAllItems>},
    {"AddSkirmishItem","base:AddSkirmishItem(itemName) - Adds an item from a blueprint",Invoke<AddItem>},
    {"AddResourceManagerType",
        "base:AddResourceManagerType(storageType, resourceType, percent, cap) - Adds a resource type to be monitored by base",
        Invoke<AddResourceType>},
    {"SetResourceCap","base:SetResourceCap(storageType, resourceType, cap) - Adds a resource cap for base",
        Invoke<SetResourceCap>},
    {"RequestExcessEconomy","base:RequestExcessEconomy() - Requests any left over econ from strat manager",
        Invoke<RequestExcessEconomy>},
};
} // namespace

AiBaseLuaBindings::AiBaseLuaBindings(LuaInitGroups& groups) : AiBaseLuaBindings(groups,nullptr) {}

AiBaseLuaBindings::AiBaseLuaBindings(LuaInitGroups& groups,Sim* sim)
    : mClass(groups.sim,"moho.skirmish_base_manager_methods",SkirmishBaseMethods(),"AiSkirmishBase") {
    Unit::RegisterReflection();
    UNIT_RegisterAiLinks();
    ECON_RegisterReflection();
    SKIRMISH_RegisterEnums();
    for (auto& fn:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"AiSkirmishBase",&SkirmishBaseMethods(),sim));
}
} // namespace Moho
