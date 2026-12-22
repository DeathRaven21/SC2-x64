#include "EntityIdentityLua.h"
#include "AiTransport.h"
#include "AniLuaInternal.h"
#include "CAiBrain.h"
#include "CategoryLua.h"
#include "EntityClass.h"
#include "EntityLua.h"
#include "GameRules.h"
#include "LuaVectors.h"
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
    if (!brain || !brain->Table().PushArgument(L).State()) lua_pushnil(L);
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

// FilterDown and Count accept entity tables or blueprint ID strings. The
// distance variant only accepts entities and ignores the vertical component.
enum class CategoryQuery { Filter,Count,Around };
template<CategoryQuery query> int QueryCategory(lua_State* L) {              // 0x893e40, 0x8941c0, 0x8944b0
    auto* sim=FindLuaSimulation(L);
    auto& category=AsEntityCategory(LuaObject(L,1));
    gpg::Vector3 center{};
    float radiusSquared=0.f;
    if constexpr (query==CategoryQuery::Around) {
        center=SCR_ReadVector3(LuaObject(L,3));
        auto radius=LuaArgument(L,4).ToNumber();
        radiusSquared=radius*radius;
    }
    int count=0;
    if constexpr (query==CategoryQuery::Filter) lua_newtable(L);
    if (lua_istable(L,2)) for (int i=1;i<=int(lua_objlen(L,2));++i) {
        lua_rawgeti(L,2,i);
        REntityBlueprint* bp=nullptr;
        if (query!=CategoryQuery::Around && lua_type(L,-1)==LUA_TSTRING) {
            if (sim && sim->mRules) bp=sim->mRules->FindEntity(RResId(lua_tostring(L,-1)));
        } else if (auto* entity=OptionalEntity(L,-1)) {
            if constexpr (query==CategoryQuery::Around) {
                auto& pos=entity->mVariable.mTransform28.position;
                float dx=center.x-pos.x,dz=center.z-pos.z;
                if (dx*dx+dz*dz<radiusSquared) bp=entity->mConstant.mBlueprint;
            } else bp=entity->mConstant.mBlueprint;
        }
        if (bp && category.mSet.Contains(unsigned(bp->mBlueprintOrdinal))) {
            ++count;
            if constexpr (query==CategoryQuery::Filter) {
                lua_rawseti(L,-2,count);
                continue;
            }
        }
        lua_pop(L,1);
    }
    if constexpr (query!=CategoryQuery::Filter) lua_pushnumber(L,float(count));
    return 1;
}

int GetCargo(lua_State* L) {                                                   // 0x7c04a0
    auto* transport=Unit::Require(L,1)->mTransport;
    if (!transport) throw LuaRuntimeError("Unit has no transport component");
    auto cargo=transport->GetCargo(false);
    lua_newtable(L);
    int index=1;
    for (auto* entity:cargo.mMembers) {
        if (!entity->Table().PushArgument(L).State()) lua_pushnil(L);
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
const LuaBinding categories[]={
    {"EntityCategoryContains","See if a unit category contains this unit",Invoke<CategoryContains>},
    {"EntityCategoryFilterDown","Filter a list of units to only those found in the category",
        Invoke<QueryCategory<CategoryQuery::Filter>>},
    {"EntityCategoryCount","Count how many units fit the specified category",
        Invoke<QueryCategory<CategoryQuery::Count>>},
    {"EntityCategoryCountAroundPosition","Count how many units fit the specified category around a position",
        Invoke<QueryCategory<CategoryQuery::Around>>},
};
const LuaBinding cargo{"GetCargo","GetCargo(self)",Invoke<GetCargo>};
} // namespace

EntityIdentityBindings::EntityIdentityBindings(LuaInitGroups& groups,Sim* sim) {
    Unit::RegisterReflection();
    UNIT_RegisterReferences();
    ENTITYCATEGORY_RegisterReflection();
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Entity",&EntityMethods()));
    for (auto& query:categories)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,query,"<global>",nullptr,sim));
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,cargo,"Unit",&UnitMethods()));
    for (auto& query:queries) mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,query));
}
} // namespace Moho
