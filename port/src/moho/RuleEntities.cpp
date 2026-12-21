#include "RuleBindings.h"
#include "RuleEntry.h"
#include "MeshBlueprint.h"
#include "ProjectileBlueprint.h"
#include "UnitBlueprint.h"

namespace Moho {
namespace {
template<class T>
T& Define(RRuleGameRulesImpl& rules,lua_State* L,BlueprintIndex<T>& index,const char* type) {
    RuleEntry input(rules,L);
    rules.ResolveName(input.key);
    auto message=gpg::STR_Printf("Initializing %s blueprint for %s",type,input.key.c_str());
    gpg::LogContext context(message.c_str());
    if (rules.SpewBlueprints()) gpg::LOG_Printf("%s",message.c_str());
    auto& item=input.GetOrAdd(index);
    rules.ApplyBlueprint(item,input.table);
    return item;
}

void Unit(RRuleGameRulesImpl& rules,lua_State* L) {                           // 0x5ad800 / 0x5ce1f0
    auto& unit=Define(rules,L,rules.mUnits,"unit");
    rules.IndexEntity(unit,"ALLUNITS");
}
void Prop(RRuleGameRulesImpl& rules,lua_State* L) {                           // 0x5ad8e0 / 0x5ce610
    auto& prop=Define(rules,L,rules.mProps,"prop");
    rules.IndexEntity(prop,nullptr);
}
void Projectile(RRuleGameRulesImpl& rules,lua_State* L) {                     // 0x5ad9c0 / 0x5cea30
    auto& projectile=Define(rules,L,rules.mProjectiles,"projectile");
    rules.IndexEntity(projectile,"ALLPROJECTILES");
}
void Mesh(RRuleGameRulesImpl& rules,lua_State* L) {                           // 0x5adaa0 / 0x5cee50
    Define(rules,L,rules.mMeshes,"mesh");
}
}

const LuaBinding RuleEntityBindings[4]{
    {"RegisterUnitBlueprint",
     "UnitBlueprint { spec } - define a type of unit",RuleBinding<Unit>},
    {"RegisterPropBlueprint",
     "PropBlueprint { spec } - define a type of prop",RuleBinding<Prop>},
    {"RegisterProjectileBlueprint",
     "ProjectileBlueprint { spec } - define a type of projectile",RuleBinding<Projectile>},
    {"RegisterMeshBlueprint",
     "MeshBlueprint { spec } - define mesh properties",RuleBinding<Mesh>}
};
void RegisterRuleEntities(lua_State* state) {
    UNIT_RegisterBlueprintReflection();
    PROJECTILE_RegisterReflection();
    MESH_RegisterReflection();
    RegisterLuaBindings(state,RuleEntityBindings,4,nullptr);
}
} // namespace Moho
