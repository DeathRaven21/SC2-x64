#include "GameRulesImpl.h"
#include "LuaTransfer.h"
#include <algorithm>
extern "C" {
#include <lua.h>
#include <lstate.h>
}

namespace Moho {
namespace {
struct Top {
    lua_State* state;
    int top=lua_gettop(state);
    ~Top() { lua_settop(state,top); }
};
}

void RRuleGameRulesImpl::AttachState(lua_State* state) {                        // 0x5b4d60
    if (!state) throw LuaRuntimeError("missing target state");
    std::lock_guard guard(mMutex);
    CollectUnlocked();
    auto* root=G(state)->mainthread;
    Top source{mState},target{root};
    lua_getglobal(mState,"__active_mods");
    auto mods=LuaCopyObject(LuaObject(mState,-1),root);
    if (!mods.Push()) lua_pushnil(root);
    lua_setglobal(root,"__active_mods");
    lua_newtable(root);
    lua_setglobal(root,"__blueprints");
    PublishCategories(root);
    mAttached.push_back({root,{}});
}

void RRuleGameRulesImpl::DetachState(lua_State* state) {                        // 0x5b5a00
    if (!state) return;
    std::lock_guard guard(mMutex);
    auto* root=G(state)->mainthread;
    auto it=std::find_if(mAttached.begin(),mAttached.end(),
                         [root](auto& attached) { return attached.state==root; });
    // The x86 search assumes a match. A repeated native detach is harmless.
    if (it==mAttached.end()) return;
    mAttached.erase(it);
    lua_pushnil(root);
    lua_setglobal(root,"__blueprints");
}

// Initial loading is single-threaded. Reload calls this under the rules
// lock. The changed sets contain ordinals even for repeated definitions.
void RRuleGameRulesImpl::ApplyBlueprint(RBlueprint& bp,LuaObject& table) {      // 0x5b46b0
    bp.Load(table);
    Top restore{mState};
    lua_getglobal(mState,"__blueprints");
    if (!lua_istable(mState,-1)) throw LuaRuntimeError("expected __blueprints table");
    if (!table.PushArgument(mState).IsPresent()) throw LuaRuntimeError("missing blueprint table");
    lua_rawseti(mState,-2,bp.mBlueprintOrdinal);
    for (auto& script:mAttached) script.dirty.insert(unsigned(bp.mBlueprintOrdinal));
}
} // namespace Moho
