#include "RuleScript.h"
#include "BackgroundTask.h"
#include "GameRulesImpl.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "SkirmishBlueprint.h"
#include "gpg/Log.h"
extern "C" {
#include <lauxlib.h>
}

namespace Moho {
namespace {
thread_local RRuleGameRulesImpl* activeRules;
thread_local CBackgroundTaskControl* control;

int UpdateProgress(lua_State*) {                                               // 0x5b2f30
    if (control) control->Checkpoint();
    return 0;
}
int GetNonShadowedBlueprintSource(lua_State* L) {                             // 0x5b2fd0 / 0x5b3040
    const char* name=LuaArgument(L,1).ToString();
    if (!name || !activeRules) return luaL_error(L,"expected a blueprint source and active rules");
    std::string path(name);
    activeRules->ResolveName(path);
    lua_pushstring(L,path.c_str());
    return 1;
}

struct RestoreTop {
    lua_State* state;
    int top=lua_gettop(state);
    ~RestoreTop() { lua_settop(state,top); }
};

}

LuaObject CallForResult(const LuaObject& fn) {                                // 0x5baec0
    auto* L=fn.State();
    if (!L) throw LuaRuntimeError("missing options function");
    RestoreTop restore{L};
    fn.Push();
    if (lua_pcall(L,0,1,0)) {
        const char* message=lua_tostring(L,-1);
        throw LuaRuntimeError(message ? message : "options call failed");
    }
    return LuaObject(L,-1);                                                   // 0x5d5f00
}

const LuaBinding RuleUtilityBindings[2]{                                       // 0x5b2f50 / 0x5b2fe0
    {"BlueprintLoaderUpdateProgress","",UpdateProgress},
    {"GetNonShadowedBlueprintSource",
     "GetNonShadowedBlueprintSource - Returns a string of where the non-shadowed blueprint data is",
     GetNonShadowedBlueprintSource}
};

RuleLoadScope::RuleLoadScope(RRuleGameRulesImpl& rules,CBackgroundTaskControl* task) {
    activeRules=&rules;
    control=task;
}
RuleLoadScope::~RuleLoadScope() {
    activeRules=nullptr;
    control=nullptr;
}
RRuleGameRulesImpl* RuleLoadScope::Rules() { return activeRules; }
CBackgroundTaskControl* RuleLoadScope::Control() { return control; }

LuaObject GetDefaultPlayerOptions(lua_State* L) {
    RestoreTop restore{L};
    auto module=LuaImport(L,"/lua/ui/lobby/lobbyComm.lua");
    if (!module.Push()) throw LuaRuntimeError("missing lobbyComm module");
    return CallForResult(LuaRawField(LuaObject(L,-1),"GetDefaultPlayerOptions"));
}

RRuleGameRulesImpl::RRuleGameRulesImpl()
    : CDiskWatchListener(nullptr,"*.bp"),mOwnedState(std::make_unique<ScriptState>()),
      mState(mOwnedState->Get()) {}                                            // 0x5d6130

void RRuleGameRulesImpl::ResetScriptState() {                                 // 0x5b4570
    gpg::LOG_Printf("Dumping GAMERULES...");
    auto next=std::make_unique<ScriptState>();
    // LuaPlus invalidates outstanding references on close. Registry
    // references must instead be released while their root is live.
    if (mOwnedState) {
        for (auto& entry:mSkirmishResponses) {
            auto* response=entry.second;
            if (response && response->mResponseData && response->mResponseData->State()==mState)
                response->mResponseData->Release();
        }
    }
    mState=next->Get();
    mOwnedState=std::move(next);
    gpg::LOG_Printf("...Gone!");
}
void RRuleGameRulesImpl::Collect() {                                           // 0x5b4600
    std::lock_guard guard(mMutex);
    CollectUnlocked();
}
void RRuleGameRulesImpl::CollectUnlocked() {
    // LuaPlus GC operation 10 finishes any active cycle and runs two more.
    lua_gc(mState,LUA_GCCOLLECT,0);
    lua_gc(mState,LUA_GCCOLLECT,0);
}
} // namespace Moho
