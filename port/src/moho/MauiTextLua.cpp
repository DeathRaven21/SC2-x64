#include "MauiText.h"
#include "MauiControlLua.h"
#include "AniLuaInternal.h"
#include "LuaBinder.h"
#include "ScriptColor.h"

namespace Moho {
namespace {
CMauiText& Text(lua_State* L) { return *ani_lua::Require<CMauiText>(L); }         // 0x9aef00
int Self(lua_State* L) { lua_settop(L,1);return 1; }
const char* String(lua_State* L) {
    auto* value=LuaArgument(L,2).ToString();
    if (!value) throw LuaRuntimeError("Expected a string");
    return value;
}

int InternalCreateText(lua_State* L) {                                        // 0x9adec0
    auto& owner=MauiControlLua::Get(L);
    auto* parent=RequireScriptObject<CMauiControl>(L,2);
    auto& text=owner.Create<CMauiText>(LuaObject(L,1),parent);
    text.OnInit();
    text.Table().PushArgument(L);
    return 1;
}
int SetNewFont(lua_State* L) {
    auto& t=Text(L);
    auto* family=String(L);
    auto font=CD3DFont::Get(LuaArgument(L,3).ToInteger(),family);
    if (!font) { lua_pushnil(L);return 1; }
    t.SetFont(std::move(font));
    return Self(L);
}
int SetText(lua_State* L) { Text(L).SetText(String(L));return Self(L); }
int GetText(lua_State* L) { lua_pushstring(L,Text(L).GetText().c_str());return 1; }
int SetNewColor(lua_State* L) {
    auto& t=Text(L);
    t.mTextColor=lua_type(L,2)==LUA_TSTRING ? SCR_Color(LuaObject(L,2)):0;
    return Self(L);
}
int SetDropShadow(lua_State* L) { Text(L).mDropShadow=LuaArgument(L,2).ToBoolean();return Self(L); }
int SetCenteredHorizontally(lua_State* L) { Text(L).mCenterX=LuaArgument(L,2).ToBoolean();return Self(L); }
int SetCenteredVertically(lua_State* L) { Text(L).mCenterY=LuaArgument(L,2).ToBoolean();return Self(L); }
int GetStringAdvance(lua_State* L) { lua_pushnumber(L,Text(L).GetStringAdvance(String(L)));return 1; }
int SetNewClipToWidth(lua_State* L) { Text(L).mClipToWidth=LuaArgument(L,2).ToBoolean();return Self(L); }

using ani_lua::Invoke;
const LuaBinding create{"InternalCreateText","InternalCreateText(luaobj,parent)",Invoke<InternalCreateText>};
const LuaBinding methods[]{
    {"SetNewFont","Text:SetNewFont(family, pointsize)",Invoke<SetNewFont>},
    {"SetText","Text:SetText(text)",Invoke<SetText>},
    {"GetText","string Text:GetText()",Invoke<GetText>},
    {"SetNewColor","Text:SetNewColor(color)",Invoke<SetNewColor>},
    {"SetDropShadow","Text:SetDropShadow(bool)",Invoke<SetDropShadow>},
    {"SetCenteredHorizontally","Text:SetCenteredHorizontally(bool)",Invoke<SetCenteredHorizontally>},
    {"SetCenteredVertically","Text:SetCenteredVertically(bool)",Invoke<SetCenteredVertically>},
    {"GetStringAdvance","number Text:GetAdvance(string) - get the advance of a string using the same font as the text control",Invoke<GetStringAdvance>},
    {"SetNewClipToWidth","SetNewClipToWidth(bool) - will cause the control to only render as many charachters as fit in its width",Invoke<SetNewClipToWidth>},
};
} // namespace

LuaMetatableFactory& MAUI_TextFactory() {
    static LuaMetatableFactory factory;                                        // 0x1577e44
    return factory;
}
void MAUI_RegisterTextMethods(lua_State* L) {
    CMauiText::RegisterReflection();
    auto& factory=MAUI_TextFactory();
    LuaInitGroups groups;
    CScrLuaClassBinder table(groups.user,"moho.text_methods",factory,"CMauiText");
    CScrLuaBaseClassSpec base(groups.user,factory,MauiControlLua::Factory(),
                              "CMauiText","derived from CMauiControl");
    CScrLuaBinder global(groups.user,create);
    std::vector<std::unique_ptr<CScrLuaBinder>> bindings;
    for (const auto& fn:methods)
        bindings.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,fn,"CMauiText",&factory));
    const int top=lua_gettop(L);
    groups.user.Apply(L);
    lua_settop(L,top);
}
} // namespace Moho
