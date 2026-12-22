#include "MauiFloatText.h"
#include "MauiControlLua.h"
#include "AniLuaInternal.h"
#include "LuaBinder.h"
#include "LuaVectors.h"
#include "ScriptColor.h"

namespace Moho {
namespace {
CMauiFloatText& Text(lua_State* L) { return *ani_lua::Require<CMauiFloatText>(L); }
int Self(lua_State* L) { lua_settop(L,1);return 1; }
const char* String(lua_State* L,int index) {
    auto* value=LuaArgument(L,index).ToString();
    if (!value) throw LuaRuntimeError("Expected a string");
    return value;
}
CD3DFont::Ptr Font(lua_State* L,int index) {
    auto* family=String(L,index);
    return CD3DFont::Get(LuaArgument(L,index+1).ToInteger(),family);
}

int InternalCreateFloatText(lua_State* L) {                                    // 0x998970
    auto& owner=MauiControlLua::Get(L);
    auto* parent=RequireScriptObject<CMauiControl>(L,2);
    auto& text=owner.Create<CMauiFloatText>(LuaObject(L,1),parent);
    if (auto font=Font(L,3)) text.SetFont(std::move(font));
    text.OnInit();
    text.Table().PushArgument(L);
    return 1;
}
int SetFloatText(lua_State* L) {                                               // 0x998c70
    auto& t=Text(L);
    t.SetText(String(L,2));
    const auto velocity=SCR_ReadVector3(LuaObject(L,3));
    t.mVelocity={velocity.x,velocity.y};
    t.mPosition=SCR_ReadVector3(LuaObject(L,4));
    t.mDuration=LuaArgument(L,5).ToNumber();
    t.mXMin=LuaArgument(L,6).ToNumber();
    t.mXMax=LuaArgument(L,7).ToNumber();
    t.mTextColor=lua_type(L,8)==LUA_TSTRING ? SCR_Color(LuaObject(L,8)):0;
    t.mDropShadow=true;
    t.mNeedsFrameUpdate=true;
    t.UpdateBounds();
    t.OnFrame(0);
    return Self(L);
}
int SetFloatFont(lua_State* L) {                                               // 0x9990a0
    auto& t=Text(L);
    auto font=Font(L,2);
    if (!font) { lua_pushnil(L);return 1; }
    t.SetFont(std::move(font));
    return Self(L);
}
int SetNewClipToWidth(lua_State* L) { Text(L).mClipToWidth=LuaArgument(L,2).ToBoolean();return Self(L); }

using ani_lua::Invoke;
const LuaBinding create{"InternalCreateFloatText","InternalCreateFloatText(luaobj,parent,fontName,fontSize)",Invoke<InternalCreateFloatText>};
const LuaBinding methods[]{
    {"SetFloatText","FloatText:SetFloatText(text, velocity, position, duration, xmin, xmax, color, font, size)",Invoke<SetFloatText>},
    {"SetFloatFont","FloatText:SetFloatFont(family, pointsize)",Invoke<SetFloatFont>},
    {"SetNewClipToWidth","FloatText:SetNewClipToWidth(bool) - will cause the control to only render as many charachters as fit in its width",Invoke<SetNewClipToWidth>},
};
} // namespace

void MAUI_RegisterFloatTextMethods(lua_State* L) {
    CMauiFloatText::RegisterReflection();
    static LuaMetatableFactory factory;
    LuaInitGroups groups;
    CScrLuaClassBinder table(groups.user,"moho.floattext_methods",factory,"CMauiFloatText");
    CScrLuaBaseClassSpec base(groups.user,factory,MAUI_TextFactory(),
                              "CMauiFloatText","derived from CMauiText");
    CScrLuaBinder global(groups.user,create);
    std::vector<std::unique_ptr<CScrLuaBinder>> bindings;
    for (const auto& fn:methods)
        bindings.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,fn,"CMauiFloatText",&factory));
    const int top=lua_gettop(L);
    groups.user.Apply(L);
    lua_settop(L,top);
}
} // namespace Moho
