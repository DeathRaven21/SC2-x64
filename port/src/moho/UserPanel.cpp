#include "UserPanel.h"
#include "UserPanelQueries.h"
#include "AbilityBlueprint.h"
#include "GameRulesImpl.h"
#include "LuaVectors.h"
#include "UserOrder.h"
#include "UserUnitLua.h"
#include "gpg/Str.h"
#include <cstdio>

namespace Moho {
namespace {
using ani_lua::Invoke;
struct Stack {
    lua_State* L;
    int top=lua_gettop(L);
    ~Stack() { lua_settop(L,top); }
};
UserOrderContext& Orders(lua_State* L) {
    return *static_cast<UserOrderContext*>(LuaBindingContext(L));
}
UserUnit* Unit(lua_State* L) { return ani_lua::Require<UserUnit>(L); }
int BlueprintByName(lua_State* L) {                                          // 0xab4b70
    auto* rules=Orders(L).rules;
    auto* id=lua_tostring(L,1);
    auto* bp=rules && id?rules->FindUnit(RResId(id)):nullptr;
    if (!bp || !bp->GetLuaObject(L).PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}
int Contains(lua_State* L) { return user_query::CategoryContains(L,Orders(L).rules); }
int Filter(lua_State* L) {                                                   // 0xaae820
    if (lua_isnoneornil(L,1) || lua_isnoneornil(L,2)) return 0;
    auto& category=AsEntityCategory(LuaObject(L,1));
    if (!lua_istable(L,2)) throw LuaRuntimeError("Expected a list of units or blueprint names");
    auto* rules=Orders(L).rules;
    lua_newtable(L);
    int out=0;
    for (int i=1;i<=int(lua_objlen(L,2));++i) {
        lua_rawgeti(L,2,i);
        const REntityBlueprint* bp=nullptr;
        if (lua_type(L,-1)==LUA_TSTRING) {
            if (rules) bp=rules->FindUnit(RResId(lua_tostring(L,-1)));
        } else bp=RequireScriptObject<UserUnit>(L,lua_gettop(L))->mBlueprint;
        // Preserve entries, including string case, duplicate IDs and unit identity.
        if (bp && category.mSet.Contains(unsigned(bp->mBlueprintOrdinal))) lua_rawseti(L,-2,++out);
        else lua_pop(L,1);
    }
    return 1;
}
int UnitId(lua_State* L) {                                                   // 0xab9c10
    auto* bp=Unit(L)->mBlueprint;
    lua_pushstring(L,bp?bp->mBlueprintId.c_str():nullptr);
    return 1;
}
int Id(lua_State* L) {                                                       // 0xab9d70
    char buffer[16]{};
    std::snprintf(buffer,sizeof buffer,"%d",int(Unit(L)->mId.value));
    lua_pushstring(L,buffer);
    return 1;
}
template<int Index> int Flag(lua_State* L) {                                 // 0xaba450, 0xaba5a0, 0xaba6f0
    lua_pushboolean(L,Unit(L)->mUnitVariable.mFlags68[Index]);
    return 1;
}
int InCategory(lua_State* L) {                                               // 0xaba840
    auto* name=lua_tostring(L,2);
    lua_pushboolean(L,name && Unit(L)->HasCategory(Orders(L).rules,name));
    return 1;
}
int Health(lua_State* L) { lua_pushnumber(L,Unit(L)->mHealth);return 1; }     // 0xabb8f0
int MaxHealth(lua_State* L) { lua_pushnumber(L,Unit(L)->mMaxHealth);return 1; } // 0xabba30
template<int Index> int Rate(lua_State* L) {                                 // 0xabbb70, 0xabbcd0
    lua_pushnumber(L,Unit(L)->mUnitVariable.mAttributes.mValues[Index]);
    return 1;
}
int Dead(lua_State* L) {                                                     // 0xabbe30
    auto* unit=ani_lua::Require<UserUnit>(L,true);
    lua_pushboolean(L,!unit || unit->mDead);
    return 1;
}
int Idle(lua_State* L) {                                                     // 0xabbf90
    auto* unit=ani_lua::Require<UserUnit>(L,true);
    lua_pushboolean(L,unit && unit->IsQueueIdle());
    return 1;
}
int Creator(lua_State* L) {                                                  // 0xabc440
    auto* creator=dynamic_cast<UserUnit*>(Unit(L)->mBuilder.Get());
    if (!creator || !creator->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}
int Position(lua_State* L) {                                                 // 0xabc5c0
    SCR_VectorObject(L,Unit(L)->mPosition).PushArgument(L);
    return 1;
}
int Army(lua_State* L) {                                                     // 0xabc750
    unsigned army=(Unit(L)->mId.value>>20)&255u;
    lua_pushinteger(L,army==255?-1:int(army)+1);
    return 1;
}
template<int Index> int Progress(lua_State* L) {                             // 0xabc8a0, 0xabcc90
    lua_pushnumber(L,Unit(L)->mUnitVariable.mUnknown2C[Index]);
    return 1;
}
int Missiles(lua_State* L) {                                                 // 0xabd4c0
    static constexpr const char* fields[3][3]{
        {"tacticalSiloBuildCount","tacticalSiloStorageCount","tacticalSiloMaxStorageCount"},
        {"antiNukeSiloBuildCount","antiNukeSiloStorageCount","antiNukeSiloMaxStorageCount"},
        {"nukeSiloBuildCount","nukeSiloStorageCount","nukeSiloMaxStorageCount"}
    };
    const auto& counts=Unit(L)->mUnitVariable.mUnknown3C;
    lua_createtable(L,0,9);
    for (int type=0;type<3;++type) for (int field=0;field<3;++field) {
        lua_pushinteger(L,counts[field][type]);
        lua_setfield(L,-2,fields[type][field]);
    }
    return 1;
}
int Ability(lua_State* L) {                                                  // 0xabd8b0
    auto* unit=ani_lua::Require<UserUnit>(L,true);
    auto* key=lua_tostring(L,2);
    bool enabled=false;
    if (unit && key) {
        auto name=gpg::STR_ToLower(key);
        for (const auto& a:unit->mUnitVariable.mAbilities)
            if (a.mBlueprint && a.mBlueprint->mResourceId.mName==name) enabled=a.mEnabled;
    }
    lua_pushboolean(L,enabled);
    return 1;
}
const LuaBinding methods[]{
    {"GetUnitId","UserUnit:GetUnitId()",Invoke<UnitId>},
    {"GetEntityId","Entity:GetEntityId()",Invoke<Id>},
    {"GetBlueprint","blueprint = UserUnit:GetBlueprint()",Invoke<user_query::Blueprint>},
    {"IsAutoMode","bool = UserUnit:IsAutoMode()",Invoke<Flag<0>>},
    {"IsAutoSurfaceMode","bool = UserUnit:IsAutoSurfaceMode()",Invoke<Flag<1>>},
    {"IsRepeatQueue","bool = UserUnit:IsRepeatQueue()",Invoke<Flag<8>>},
    {"IsInCategory","bool = UserUnit:IsInCategory(category)",Invoke<InCategory>},
    {"GetHealth","GetHealth() -- return current health",Invoke<Health>},
    {"GetMaxHealth","GetMaxHealth() -- return max health",Invoke<MaxHealth>},
    {"GetBuildRate","GetBuildRate() -- return current unit build rate",Invoke<Rate<14>>},
    {"GetRepairRate","GetRepairRate() -- return current unit repair rate",Invoke<Rate<16>>},
    {"IsDead","IsDead() -- return true if the unit has been destroyed",Invoke<Dead>},
    {"IsIdle","IsIdle() -- return true if the unit is idle",Invoke<Idle>},
    {"GetCreator","GetCreator() -- returns the units creator, or nil",Invoke<Creator>},
    {"GetPosition","VECTOR3 GetPosition() - returns the current world posititon of the unit",Invoke<Position>},
    {"GetArmy","GetArmy() -- returns the army index",Invoke<Army>},
    {"GetFuelRatio","GetFuelRatio()",Invoke<Progress<0>>},
    {"GetWorkProgress","GetWorkProgress()",Invoke<Progress<3>>},
    {"GetMissileInfo","table GetMissileInfo() - returns a table of the missile info for this unit",Invoke<Missiles>},
    {"IsAbilityEnabled","IsAbilityEnabled(abilityId) -- return true if the ability is currently enabled",Invoke<Ability>},
};
const LuaBinding globals[]{
    {"EntityCategoryContains","See if a unit category contains this unit",Invoke<Contains>},
    {"EntityCategoryFilterDown","Filter a list of units by category",Invoke<Filter>},
    {"GetUnitBlueprintByName","blueprint = GetUnitBlueprintByName(bpName)",Invoke<BlueprintByName>}
};
void Publish(lua_State* L,RRuleGameRules* rules) {
    lua_getglobal(L,"__blueprints");
    if (lua_isnil(L,-1)) { lua_newtable(L);lua_setglobal(L,"__blueprints"); }
    lua_pop(L,1);
    auto* catalog=dynamic_cast<RRuleGameRulesImpl*>(rules);
    if (!catalog) return;
    lua_getglobal(L,"categories");
    if (lua_isnil(L,-1)) catalog->PublishCategories(L);
    else if (lua_istable(L,-1)) {
        // Cursor setup can already have exposed a category in this state.
        for (auto& [name,value]:catalog->mCategories.Entries()) {
            lua_getfield(L,-1,name.c_str());
            bool missing=lua_isnil(L,-1);
            lua_pop(L,1);
            if (missing && MakeLuaCategory(L,value).Push()) lua_setfield(L,-2,name.c_str());
        }
    }
    lua_pop(L,1);
}
} // namespace

UserPanel::UserPanel(lua_State* L,UserOrderContext& orders)
    : mState(L),mOrders(orders) {
    Stack stack{L};
    RegisterLuaVectors(L);
    LuaInitGroups groups;
    UserUnitLuaBindings selection(groups);
    std::vector<std::unique_ptr<CScrLuaBinder>> forms;
    for (const auto& f:methods)
        forms.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,f,"UserUnit",&UserUnitMethods(),&orders));
    for (const auto& f:globals)
        forms.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,f,"<global>",nullptr,&orders));
    groups.user.Apply(L);
    mMethods=UserUnitMethods().Get(L);
    // References in this set must never extend a retired object's lifetime.
    lua_newtable(L);
    lua_newtable(L);
    lua_pushliteral(L,"k");
    lua_setfield(L,-2,"__mode");
    lua_setmetatable(L,-2);
    mBound=LuaObject(L,-1);
    lua_pop(L,1);
    Publish(L,orders.rules);
    AttachUnits();
}

bool UserPanel::Attach(UserUnit& unit) const {
    auto* L=mState;
    Stack stack{L};
    if (!unit.Table().State()) {
        lua_newtable(L);
        if (!unit.Attach(LuaObject(L,-1))) return false;
    }
    if (unit.Table().State()!=L || !unit.Table().Push()) return false;
    int table=lua_gettop(L);
    if (!mBound.Push()) return false;
    int boundIndex=lua_gettop(L);
    lua_pushvalue(L,table);
    lua_rawget(L,boundIndex);
    if (lua_toboolean(L,-1)) return true;
    lua_pop(L,1);
    if (!mMethods.Push()) return false;
    int methodsIndex=lua_gettop(L);
    // Preserve custom fields and any methods supplied by a unit's UI script.
    lua_pushnil(L);
    while (lua_next(L,methodsIndex)) {
        if (lua_type(L,-2)==LUA_TSTRING && lua_isfunction(L,-1) && *lua_tostring(L,-2)!='_') {
            const char* name=lua_tostring(L,-2);
            lua_getfield(L,table,name);
            bool missing=lua_isnil(L,-1);
            lua_pop(L,1);
            if (missing) lua_setfield(L,table,name);
            else lua_pop(L,1);
        } else lua_pop(L,1);
    }
    lua_pushvalue(L,table);
    lua_pushboolean(L,1);
    lua_rawset(L,boundIndex);
    return true;
}

void UserPanel::AttachUnits() const {
    for (auto& item:mOrders.entities) {
        if (auto* unit=dynamic_cast<UserUnit*>(item.second))
            if (!Attach(*unit)) throw LuaRuntimeError("Player unit belongs to a different UI state");
    }
}
} // namespace Moho
