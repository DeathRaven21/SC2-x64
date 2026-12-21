#include "RuleBindings.h"
#include "RuleEntry.h"
#include "WeaponBlueprint.h"

namespace Moho {
namespace {
void Weapon(RRuleGameRulesImpl& rules,lua_State* L) {                          // 0x5b1e40
    RuleEntry input(rules,L);
    gpg::LogContext context(gpg::STR_Printf("Initializing weapon for %s",input.key.c_str()).c_str());
    // The first pass establishes ordinals for unit references. The weapon
    // itself needs the categories defined by the subsequent entity pass.
    input.GetOrAdd(rules.mWeapons);
}

void PostInitWeapon(RRuleGameRulesImpl& rules,lua_State* L) {                  // 0x5b22a0
    RuleEntry input(rules,L);
    gpg::LogContext context(gpg::STR_Printf("Post Initialization for %s",input.key.c_str()).c_str());
    auto pos=rules.mWeapons.find(input.key);
    if (pos==rules.mWeapons.end()) return;
    auto& weapon=*pos->second;
    rules.ApplyBlueprint(weapon,input.table);

    lua_pushliteral(L,"MuzzleSalvoSize");
    lua_rawget(L,1);
    LuaArgument muzzle(L,-1);
    unsigned size=muzzle.IsNumber() ? unsigned(muzzle.ToInteger()) : 1;
    lua_pop(L,1);
    lua_pushliteral(L,"RackBones");
    lua_rawget(L,1);
    unsigned racks=lua_istable(L,-1) ? LuaLength(L,-1) : 1;
    lua_pop(L,1);
    weapon.mSalvoSize=int(size*racks);                                        // low 32 bits of imul
}
}

const LuaBinding RuleWeaponBindings[2]{
    {"RegisterWeaponBlueprint",
     "WeaponBlueprint { spec } - define a type of weapon",RuleBinding<Weapon>},
    {"PostInitWeaponBlueprint",
     "PostInitWeaponBlueprint { spec } - runs post initialization on weapon blueprint for entity category requirements.",RuleBinding<PostInitWeapon>}
};
void RegisterRuleWeapons(lua_State* state) {
    WEAPON_RegisterReflection();
    RegisterLuaBindings(state,RuleWeaponBindings,2,nullptr);
}
} // namespace Moho
