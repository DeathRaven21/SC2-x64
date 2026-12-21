#include "GameRulesImpl.h"
#include "CategoryLua.h"
#include "Disk.h"
#include "DiskWatch.h"
#include "DoScript.h"
#include "LuaGameLibraries.h"
#include "LuaTransfer.h"
#include "MemLogScope.h"
#include "RuleBindings.h"
#include "UnitBlueprint.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
void ApplyCore(RRuleGameRulesImpl& rules,LuaInitGroup* core) {
    auto* state=rules.State();
    if (core) core->Apply(state);
    else {
        LuaInitGroups groups;
        CategoryLuaBindings categories(groups);
        groups.core.Apply(state);
        RegisterGameDataBindings(state);
    }
    RegisterLuaBindings(state,&SRuleFootprintsBlueprint::Binding(),1,&rules.mFootprints);
    RegisterLuaBindings(state,RuleUtilityBindings,2,nullptr);
    EFX_RegisterBlueprintReflection();
    RegisterLuaBindings(state,RuleEffectBindings,3,nullptr);
    RegisterRuleItems(state);
    RegisterRuleSkirmish(state);
    RegisterRuleWeapons(state);
    RegisterRuleEntities(state);
}
}

// 0x5ace90 / 0x5b3140. The input is a serialized Lua object, not source
// text. An empty buffer creates a fresh table instead of decoding nil.
std::unique_ptr<RRuleGameRulesImpl> RRuleGameRulesImpl::Create(
    const std::string& mods,CBackgroundTaskControl* task,const RuleStartup& startup) {
    // Standalone hosts do not run the executable's rules type initializer.
    // The first map digest needs the named footprint type as well.
    RULES_RegisterReflection();
    auto rules=std::make_unique<RRuleGameRulesImpl>();
    rules->mSpewBlueprints=startup.spewBlueprints;
    rules->Listen(startup.watch ? *startup.watch : CDiskWatchService::Instance().Host());
    auto* state=rules->State();
    ApplyCore(*rules,startup.core);
    LuaObject decoded;
    if (mods.empty()) lua_newtable(state);
    else {
        decoded=LuaDecode(mods,state);
        if (!decoded.Push()) lua_pushnil(state);
    }
    lua_setglobal(state,"__active_mods");

    try {
        MemLogScope memory("MEM: %i bytes RULE");
        RuleLoadScope scope(*rules,task);
        if (startup.load) startup.load(state,"/lua/RuleInit.lua");
        else DoScript(state,"/lua/RuleInit.lua");
    } catch (const std::runtime_error&) {
        // The handler at 0x5b3824 continues with the partial catalog.
    }
    rules->FinishCategories();
    rules->Collect();
    (startup.evict ? startup.evict : DISK_Evict)("/gamedata/bp.scd");
    return rules;
}

void RRuleGameRulesImpl::PublishCategories(lua_State* state) const {
    int top=lua_gettop(state);
    try {
        lua_newtable(state);
        lua_pushvalue(state,-1);
        lua_setglobal(state,"categories");
        for (const auto& [name,category]:mCategories.Entries()) {
            auto copy=MakeLuaCategory(state,category);
            if (!copy.Push()) throw LuaRuntimeError("missing category value");
            lua_setfield(state,-2,name.c_str());
        }
    } catch (...) {
        lua_settop(state,top);
        throw;
    }
    lua_settop(state,top);
}

void RRuleGameRulesImpl::FinishCategories() {                                  // 0x5b47a0
    PublishCategories(mState);
    for (const auto& entry:mUnits) ApplyUnitCategories(*entry.second);
}
} // namespace Moho
