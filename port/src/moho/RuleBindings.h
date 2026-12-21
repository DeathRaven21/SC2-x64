#pragma once
#include "RuleScript.h"
#include <exception>
extern "C" {
#include <lua.h>
}

namespace Moho {
extern const LuaBinding RuleEffectBindings[3];
extern const LuaBinding RuleItemBindings[10];
void RegisterRuleItems(lua_State*);
extern const LuaBinding RuleSkirmishBindings[6];
void RegisterRuleSkirmish(lua_State*);
extern const LuaBinding RuleWeaponBindings[2];
void RegisterRuleWeapons(lua_State*);
extern const LuaBinding RuleEntityBindings[4];
void RegisterRuleEntities(lua_State*);

// Use the catalog for the active RuleInit or ReloadBlueprint, including
// callbacks reached indirectly through a Lua function.
template<void (*Load)(RRuleGameRulesImpl&,lua_State*)>
int RuleBinding(lua_State* state) {
    try {
        auto* rules=RuleLoadScope::Rules();
        if (!rules) throw LuaRuntimeError("missing active rules for blueprint");
        if (!lua_istable(state,1)) throw LuaRuntimeError("expected a blueprint table");
        Load(*rules,state);
        return 0;
    } catch (const std::exception& error) {
        lua_pushstring(state,error.what());
    } catch (...) {
        lua_pushliteral(state,"error loading blueprint");
    }
    return lua_error(state);
}
} // namespace Moho
