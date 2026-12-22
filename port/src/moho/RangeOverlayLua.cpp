#include "RangeOverlayLua.h"
#include "AniLuaInternal.h"
#include "CategoryLua.h"
#include "LuaTable.h"
#include "RangeRenderer.h"
#include "ScriptColor.h"

namespace Moho {
namespace {
int Define(lua_State* L) {                                                    // 0xa459f0
    auto* session=static_cast<RangeOverlaySession*>(LuaBindingContext(L));
    if (!session || !session->renderer) return 0;
    auto* name=LuaArgument(L,1).ToString();
    if (!name) throw LuaRuntimeError("expected overlay filter name");
    auto number=[L](int i) { return LuaArgument(L,i).ToNumber(); };
    const bool cutout=LuaArgument(L,10).ToBoolean();
    const draw::Point2 outer{number(8),number(9)},inner{number(6),number(7)};
    const auto rollover=SCR_Color(LuaObject(L,5));
    const auto selected=SCR_Color(LuaObject(L,4));
    const auto normal=SCR_Color(LuaObject(L,3));
    LuaObject category(L,2);
    session->renderer->Define(name,AsEntityCategory(category),normal,selected,rollover,
                              inner,outer,cutout);
    return 0;
}

int Select(lua_State* L) {                                                    // 0xa45e80
    auto* session=static_cast<RangeOverlaySession*>(LuaBindingContext(L));
    if (!session || !lua_istable(L,1)) return 0;
    std::vector<std::string> names;
    for (LuaTableIterator it(LuaObject(L,1));it;++it) {
        auto* name=it.Value().PushArgument().ToString();
        if (!name) {
            lua_pop(L,1);
            throw LuaRuntimeError("expected overlay filter name");
        }
        names.emplace_back(name);
        lua_pop(L,1);
    }
    session->names=std::move(names);
    return 0;
}
const LuaBinding filter{"SetOverlayFilter","SetOverlayFilter()",ani_lua::Invoke<Define>};
const LuaBinding filters{"SetOverlayFilters","SetOverlayFilters(list)",ani_lua::Invoke<Select>};
} // namespace

RangeOverlayLuaBindings::RangeOverlayLuaBindings(LuaInitGroups& groups,RangeOverlaySession* session)
    : define(groups.user,filter,"<global>",nullptr,session),
      select(groups.user,filters,"<global>",nullptr,session) {}

void RegisterRangeOverlayBindings(lua_State* L,RangeOverlaySession* session) {
    LuaInitGroups groups;
    RangeOverlayLuaBindings bindings(groups,session);
    groups.user.Apply(L);
}
} // namespace Moho
