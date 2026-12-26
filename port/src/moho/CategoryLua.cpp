#include "CategoryLua.h"
#include "GameRules.h"
#include "LuaTable.h"
#include <algorithm>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {

LuaMetatableFactory& Factory() {                                              // 0x5d5240, 0x106a3b0
    static LuaMetatableFactory factory{LuaSaveSlot::EntityCategory};
    return factory;
}

struct RestoreTop {
    lua_State* state;
    int top;
    explicit RestoreTop(lua_State* L) : state(L),top(lua_gettop(L)) {}
    ~RestoreTop() { lua_settop(state,top); }
};

using Operation=EntityCategory (EntityCategory::*)(const EntityCategory&) const;
template<Operation op> int Combine(lua_State* L) {                            // 0x606180, 0x606330, 0x6064e0
    LuaObject first(L,1),second(L,2);
    auto& left=AsEntityCategory(first);
    auto& right=AsEntityCategory(second);
    auto result=MakeLuaCategory(L,(left.*op)(right));
    if (!result.PushArgument(L).IsPresent()) throw LuaRuntimeError("cannot push EntityCategory");
    return 1;
}

int Units(lua_State* L) {                                                     // 0x606690
    LuaObject object(L,1);
    auto& category=AsEntityCategory(object);
    auto& set=category.mSet;
    lua_newtable(L);
    int index=1;
    auto* rules=category.mHelper.mRules;
    for (auto i=set.GetNext(~0u);i!=set.Max();i=set.GetNext(i)) {
        auto* bp=rules ? rules->AtOrdinal(int(i)) : nullptr;
        if (!bp) throw LuaRuntimeError("missing EntityCategory blueprint");
        lua_pushstring(L,bp->mBlueprintId.c_str());
        lua_rawseti(L,-2,index++);
    }
    return 1;
}

int Empty(lua_State* L) {                                                     // 0x6068f0
    LuaObject object(L,1);
    lua_pushboolean(L,AsEntityCategory(object).empty());
    return 1;
}

template<int (*Function)(lua_State*)> int Bind(lua_State* L) {
    try { return Function(L); }
    catch (const std::exception& e) { lua_pushstring(L,e.what()); }
    catch (...) { lua_pushliteral(L,"EntityCategory callback failed"); }
    return lua_error(L);
}
} // namespace

LuaObject MakeLuaCategory(lua_State* L,const EntityCategory& value) {
    ENTITYCATEGORY_RegisterReflection();
    auto meta=Factory().Get(L);
    RestoreTop guard(L);
    LuaObject result;
    result.AssignRefCopy(L,gpg::REF_MakeDynamic(const_cast<EntityCategory*>(&value)));
    if (result.PushArgument(L).Type()!=LUA_TUSERDATA || meta.PushArgument(L).Type()!=LUA_TTABLE)
        throw LuaRuntimeError("invalid EntityCategory metatable");
    lua_setmetatable(L,-2);
    return result;
}

const EntityCategory& AsEntityCategory(const LuaObject& object) {
    auto* L=object.State();
    if (!L) throw LuaRuntimeError("expected EntityCategory");
    RestoreTop guard(L);
    auto value=LuaIsTable(object) ? LuaRawField(object,"_c_object") : object;
    if (value.PushArgument(L).Type()!=LUA_TUSERDATA || lua_objlen(L,-1)<sizeof(gpg::RType*))
        throw LuaRuntimeError("expected EntityCategory");
    auto** header=static_cast<gpg::RType**>(lua_touserdata(L,-1));
    auto* type=*header;
    // The original dereferences the header directly. Reject unrelated or
    // finalized userdata before following a reflected base-class offset.
    auto* target=gpg::RTYPE_Of<EntityCategory>();
    if (type!=target) {
        const auto& types=gpg::RTYPE_GetList();
        if (std::find(types.begin(),types.end(),type)==types.end())
            throw LuaRuntimeError("expected EntityCategory");
    }
    if (!type || lua_objlen(L,-1)!=sizeof(type)+type->mSize)
        throw LuaRuntimeError("expected EntityCategory");
    auto ref=gpg::REF_UpcastStatic({header+1,type},target);
    if (!ref.mObj) throw LuaRuntimeError("expected EntityCategory");
    return *static_cast<const EntityCategory*>(ref.mObj);
}

const std::array<LuaBinding,5> CategoryLuaBindings::entries{{
    {"__add","Generate a category list that is the sum of both categories",Bind<Combine<(&EntityCategory::operator+)>>},
    {"__sub","Generate a category list of units that is of cat1 but not of cat2",Bind<Combine<(&EntityCategory::operator-)>>},
    {"__mul","Generate a category list that is an intersection of cat1 and cat2",Bind<Combine<(&EntityCategory::operator*)>>},
    {"EntityCategoryGetUnitList","Get a list of units blueprint names from a category",Bind<Units>},
    {"EntityCategoryEmpty","Test for an empty category",Bind<Empty>}
}};

CategoryLuaBindings::CategoryLuaBindings(LuaInitGroups& groups)
    : mClass(groups.core,"moho.EntityCategory",Factory(),"EntityCategory") {
    ENTITYCATEGORY_RegisterReflection();
    for (unsigned i=0;i<3;++i)
        mFunctions[i].emplace(groups.core,entries[i],"EntityCategory",&Factory());
    for (unsigned i=3;i<entries.size();++i)
        mFunctions[i].emplace(groups.core,entries[i]);
}

} // namespace Moho
