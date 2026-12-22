#include "MauiScrollbar.h"
#include "MauiControlLua.h"
#include "AniLuaInternal.h"
#include "BatchCache.h"
#include "LuaBinder.h"

namespace Moho {
namespace {
CMauiScrollbar& Bar(lua_State* L) { return *ani_lua::Require<CMauiScrollbar>(L); }
int Self(lua_State* L) { lua_settop(L,1);return 1; }
int InternalCreateScrollbar(lua_State* L) {                                    // 0x9ac0f0
    auto* parent=RequireScriptObject<CMauiControl>(L,2);
    EMauiScrollAxis axis=MSA_Vert;
    auto ref=gpg::REF_Make(&axis);
    if (auto* name=LuaArgument(L,3).ToString()) ref.mType->SetLexical(ref,name);
    auto& bar=MauiControlLua::Get(L).Create<CMauiScrollbar>(LuaObject(L,1),parent,axis);
    bar.OnInit();
    bar.Table().PushArgument(L);
    return 1;
}
int SetScrollable(lua_State* L) {                                              // 0x9ac340
    Bar(L).SetScrollable(RequireScriptObject<CMauiControl>(L,2));
    return Self(L);
}
int SetTextures(lua_State* L) {                                                // 0x9ac520
    auto& bar=Bar(L);
    auto& cache=*static_cast<BatchTextureCache*>(LuaBindingContext(L));
    CMauiScrollbar::Textures parts;
    for (int slot=2;slot<=5;++slot) {
        if (lua_isnoneornil(L,slot)) continue;
        const auto* name=LuaArgument(L,slot).ToString();
        if (name) parts[slot-2]=cache.File(name,1);
        if (!parts[slot-2]) parts[slot-2]=cache.Solid(0xffaaaa00u);
    }
    bar.SetTextures(parts);
    return Self(L);
}
int DoScrollLines(lua_State* L) {                                              // 0x9acb60
    auto& bar=Bar(L);
    if (auto* c=bar.Scrollable()) c->ScrollLines(bar.mAxis,LuaArgument(L,2).ToNumber());
    return Self(L);
}
int DoScrollPages(lua_State* L) {                                              // 0x9acd20
    auto& bar=Bar(L);
    if (auto* c=bar.Scrollable()) c->ScrollPages(bar.mAxis,LuaArgument(L,2).ToNumber());
    return Self(L);
}
int GetVisibleLines(lua_State* L) {                                            // 0x9acee0
    MauiScrollValues range{};
    if (auto* c=Bar(L).Scrollable()) range=c->GetScrollValues(MSA_Vert);
    lua_pushnumber(L,range[2]);
    lua_pushnumber(L,range[3]);
    return 2;
}
using ani_lua::Invoke;
const LuaBinding methods[]{
    {"InternalCreateScrollbar","InternalCreateScrollbar(luaobj,parent,axis) -- for internal use by CreateScrollBar()",Invoke<InternalCreateScrollbar>},
    {"SetScrollable","Scrollbar:SetScrollable(scrollable) -- set the scrollable object connected to this scrollbar",Invoke<SetScrollable>},
    {"SetNewTextures","Scrollbar:SetTextures(background, thumbMiddle, thumbTop, thumbBottom)",Invoke<SetTextures>},
    {"DoScrollLines","DoScrollLines(float)",Invoke<DoScrollLines>},
    {"DoScrollPages","DoScrollPages(float)",Invoke<DoScrollPages>},
    {"GetVisibleLines","topLine, botLine= GetVisibleLines()",Invoke<GetVisibleLines>}
};
} // namespace

void MAUI_RegisterScrollbarMethods(lua_State* L,BatchTextureCache* cache) {
    if (!cache) cache=&BatchTextureCache::Get();
    CMauiScrollbar::RegisterReflection();
    static LuaMetatableFactory factory;
    LuaInitGroups groups;
    CScrLuaClassBinder table(groups.user,"moho.scrollbar_methods",factory,"CMauiScrollbar");
    CScrLuaBaseClassSpec parent(groups.user,factory,MauiControlLua::Factory(),
                                "CMauiScrollbar","derived from CMauiControl");
    std::vector<std::unique_ptr<CScrLuaBinder>> forms;
    for (auto& fn:methods) {
        const bool global=&fn==methods;
        forms.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,fn,
            global?"<global>":"CMauiScrollbar",global?nullptr:&factory,cache));
    }
    const int top=lua_gettop(L);
    groups.user.Apply(L);
    lua_settop(L,top);
}
} // namespace Moho
