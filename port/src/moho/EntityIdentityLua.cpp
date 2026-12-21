#include "EntityIdentityLua.h"
#include "AiTransport.h"
#include "AniLuaInternal.h"
#include "CAiBrain.h"
#include "CategoryLua.h"
#include "EntityClass.h"
#include "EntityLua.h"
#include "GameRules.h"
#include "ReconBlip.h"
#include "ResourceId.h"
#include "SimArmy.h"
#include "SimBoot.h"
#include "SimLuaContext.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitReferences.h"
#include <cstdint>

namespace Moho {
namespace {
using ani_lua::Invoke;

int IsEntity(lua_State* L) {                                                  // 0x899380
    lua_pushboolean(L,OptionalEntity(L,1)!=nullptr);
    return 1;
}

// The typed queries require a valid entity. A match returns its attached
// table, preserving script identity even when called with a proxy.
template<auto Cast> int AsEntity(lua_State* L) {
    auto* entity=Entity::Require(L,1);
    if (!(entity->*Cast)() || !entity->Table().PushArgument(L).State()) lua_pushnil(L);
    return 1;
}

int GetAIBrain(lua_State* L) {                                                 // 0x773670
    auto* entity=Entity::Require(L,1);
    auto* unit=entity->AsUnit();
    if (!unit)
        if (auto* blip=entity->AsBlip()) unit=blip->mSource.Get();
    auto* army=unit ? unit->mArmy:nullptr;
    auto* brain=army ? army->GetBrain():nullptr;
    if (!brain || !brain->Table().Push()) lua_pushnil(L);
    return 1;
}

int GetArmy(lua_State* L) {                                                    // 0x773b90
    auto index=Entity::Require(L,1)->ArmyIndex();
    lua_pushnumber(L,index==~0u ? -1:int(index+1));
    return 1;
}

int GetEntityId(lua_State* L) {                                                // 0x774c30
    auto value=Entity::Require(L,1)->mConstant.mEntity.value;
    // The original formats the 32-bit ID with %d, preserving every bit even
    // when the integer cannot be represented exactly in a Lua number.
    lua_pushstring(L,std::to_string(std::int32_t(value)).c_str());
    return 1;
}

int CategoryContains(lua_State* L) {                                           // 0x893bf0
    auto& category=AsEntityCategory(LuaObject(L,1));
    REntityBlueprint* bp=nullptr;
    if (lua_isstring(L,2)) {
        auto* sim=FindLuaSimulation(L);
        if (sim && sim->mRules) bp=sim->mRules->FindEntity(RResId(lua_tostring(L,2)));
    } else if (auto* entity=OptionalEntity(L,2)) {
        bp=entity->mConstant.mBlueprint;
    }
    lua_pushboolean(L,bp && category.mSet.Contains(unsigned(bp->mBlueprintOrdinal)));
    return 1;
}

int GetCargo(lua_State* L) {                                                   // 0x7c04a0
    auto* transport=Unit::Require(L,1)->mTransport;
    if (!transport) throw LuaRuntimeError("Unit has no transport component");
    auto cargo=transport->GetCargo(false);
    lua_newtable(L);
    int index=1;
    for (auto* entity:cargo.mMembers) {
        if (!entity->Table().Push()) lua_pushnil(L);
        lua_rawseti(L,-2,index++);
    }
    return 1;
}

const LuaBinding queries[]={
    {"IsEntity","bool = IsEntity(object)",Invoke<IsEntity>},
    {"IsUnit","Unit = IsUnit(entity)",Invoke<AsEntity<&Entity::AsUnit>>},           // 0x8994c0
    {"IsProp","Prop = IsProp(entity)",Invoke<AsEntity<&Entity::AsProp>>},           // 0x899630
    {"IsBlip","Blip = IsBlip(entity)",Invoke<AsEntity<&Entity::AsBlip>>},           // 0x8997a0
    {"IsProjectile","Projectile = IsProjectile(entity)",Invoke<AsEntity<&Entity::AsProjectile>>}, // 0x899910
};
const LuaBinding methods[]={
    {"GetAIBrain","GetAIBrain(self)",Invoke<GetAIBrain>},
    {"GetArmy","GetArmy(self)",Invoke<GetArmy>},
    {"GetEntityId","Entity:GetEntityId()",Invoke<GetEntityId>},
};
const LuaBinding contains{"EntityCategoryContains","See if a unit category contains this unit",
                          Invoke<CategoryContains>};
const LuaBinding cargo{"GetCargo","GetCargo(self)",Invoke<GetCargo>};
} // namespace

EntityIdentityBindings::EntityIdentityBindings(LuaInitGroups& groups,Sim* sim) {
    Unit::RegisterReflection();
    UNIT_RegisterReferences();
    ENTITYCATEGORY_RegisterReflection();
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Entity",&EntityMethods()));
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,contains,"<global>",nullptr,sim));
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,cargo,"Unit",&UnitMethods()));
    for (auto& query:queries) mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,query));
}
} // namespace Moho
