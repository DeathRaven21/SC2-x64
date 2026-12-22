#include "MauiBorderLua.h"
#include "MauiBorder.h"
#include "MauiControlLua.h"
#include "AniLuaInternal.h"
#include "BatchCache.h"
#include "LuaBinder.h"
#include "ScriptColor.h"

namespace Moho {
namespace {
BatchTextureCache& Cache(lua_State* L) {
    return *static_cast<BatchTextureCache*>(LuaBindingContext(L));
}
int Self(lua_State* L) { lua_settop(L,1);return 1; }
int InternalCreateBorder(lua_State* L) {                                       // 0x9822a0
    auto* parent=RequireScriptObject<CMauiControl>(L,2);
    auto& c=MauiControlLua::Get(L).Create<CMauiBorder>(LuaObject(L,1),parent);
    c.OnInit();
    return Self(L);
}
int SetNewTextures(lua_State* L) {                                             // 0x9824b0
    auto* c=ani_lua::Require<CMauiBorder>(L);
    CMauiBorder::Textures parts;
    for (int slot=7;slot>=2;--slot) {
        if (lua_isnoneornil(L,slot)) continue;
        if (auto* name=LuaArgument(L,slot).ToString()) parts[slot-2]=Cache(L).File(name,1);
    }
    c->SetTextures(parts);
    return Self(L);
}
int SetSolidColor(lua_State* L) {                                              // 0x982a90
    auto* c=ani_lua::Require<CMauiBorder>(L);
    std::uint32_t color=0;
    if (lua_type(L,2)!=LUA_TSTRING || !SCR_ParseColor(lua_tostring(L,2),color)) color=0;
    CMauiBorder::Textures parts;
    parts.fill(Cache(L).Solid(color));
    c->SetTextures(parts);
    return Self(L);
}

using ani_lua::Invoke;
const LuaBinding methods[]{
    {"InternalCreateBorder","InternalCreateBorder(luaobj,parent) -- for internal use by CreateBorder()",Invoke<InternalCreateBorder>},
    {"SetNewTextures","SetNewTextures(vertical, horizontal, upperLeft, upperRight, lowerLeft, lowerRight)",Invoke<SetNewTextures>},
    {"SetSolidColor","SetSolidColor(color)",Invoke<SetSolidColor>},
};
} // namespace

void MAUI_RegisterBorderMethods(lua_State* L,BatchTextureCache* cache) {
    if (!cache) cache=&BatchTextureCache::Get();
    CMauiBorder::RegisterReflection();
    static LuaMetatableFactory factory;
    LuaInitGroups groups;
    CScrLuaClassBinder table(groups.user,"moho.border_methods",factory,"CMauiBorder");
    CScrLuaBaseClassSpec parent(groups.user,factory,MauiControlLua::Factory(),
                                "CMauiBorder","derived from CMauiControl");
    CScrLuaBinder create(groups.user,methods[0],"<global>",nullptr,cache);
    CScrLuaBinder set(groups.user,methods[1],"CMauiBorder",&factory,cache);
    CScrLuaBinder solid(groups.user,methods[2],"CMauiBorder",&factory,cache);
    const int top=lua_gettop(L);
    groups.user.Apply(L);
    lua_settop(L,top);
}
} // namespace Moho
