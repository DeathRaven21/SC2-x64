#include "MauiEditLua.h"
#include "MauiEdit.h"
#include "MauiControlLua.h"
#include "AniLuaInternal.h"
#include "LuaBinder.h"
#include "ScriptColor.h"
#include <algorithm>

namespace Moho {
namespace {
CMauiEdit& Edit(lua_State* L) { return *ani_lua::Require<CMauiEdit>(L); }         // 0x9959f0
int Self(lua_State* L) { lua_settop(L,1);return 1; }
int Number(lua_State* L,float value) { lua_pushnumber(L,value);return 1; }
int Boolean(lua_State* L,bool value) { lua_pushboolean(L,value);return 1; }
int Color(lua_State* L,std::uint32_t value) {
    SCR_ColorObject(L,value).Push();
    return 1;
}
std::uint32_t ReadColor(lua_State* L,int index=2) {
    return lua_type(L,index)==LUA_TSTRING ? SCR_Color(LuaObject(L,index)):0;
}
const char* Text(lua_State* L) {
    auto* text=LuaArgument(L,2).ToString();
    if (!text) throw LuaRuntimeError("Expected a string");
    return text;
}

int InternalCreateEdit(lua_State* L) {                                       // 0x991c50
    auto& owner=MauiControlLua::Get(L);
    auto* parent=RequireScriptObject<CMauiControl>(L,2);
    auto& edit=owner.Create<CMauiEdit>(LuaObject(L,1),parent);
    edit.mWindows=owner.WindowServices();
    edit.OnInit();
    edit.Table().PushArgument(L);
    return 1;
}
int SetNewFont(lua_State* L) {
    auto& edit=Edit(L);
    auto* family=Text(L);
    auto font=CD3DFont::Get(LuaArgument(L,3).ToInteger(),family);
    if (!font) { lua_pushnil(L);return 1; }
    edit.SetFont(std::move(font));
    return Self(L);
}
int SetNewForegroundColor(lua_State* L) { Edit(L).mForeground=ReadColor(L);return Self(L); }
int GetForegroundColor(lua_State* L) { return Color(L,Edit(L).mForeground); }
int SetNewBackgroundColor(lua_State* L) { Edit(L).SetBackgroundColor(ReadColor(L));return Self(L); }
int GetBackgroundColor(lua_State* L) { return Color(L,Edit(L).mBackground); }
int ShowBackground(lua_State* L) { Edit(L).mShowBackground=LuaArgument(L,2).ToBoolean();return Self(L); }
int IsBackgroundVisible(lua_State* L) { return Boolean(L,Edit(L).mShowBackground); }
int ClearText(lua_State* L) { Edit(L).ClearText();return Self(L); }
int SetText(lua_State* L) { Edit(L).SetText(Text(L));return Self(L); }
int GetText(lua_State* L) { lua_pushstring(L,Edit(L).mText.c_str());return 1; }
int SetMaxChars(lua_State* L) {
    Edit(L).SetMaxChars(std::max(1,LuaArgument(L,2).ToInteger()));
    return Self(L);
}
int GetMaxChars(lua_State* L) { return Number(L,float(Edit(L).mMaxChars)); }
int SetCaretPosition(lua_State* L) { Edit(L).SetCaretPosition(LuaArgument(L,2).ToInteger());return Self(L); }
int GetCaretPosition(lua_State* L) { return Number(L,float(Edit(L).mCaret)); }
int ShowCaret(lua_State* L) { Edit(L).mShowCaret=LuaArgument(L,2).ToBoolean();return Self(L); }
int IsCaretVisible(lua_State* L) { return Boolean(L,Edit(L).mShowCaret); }
int SetNewCaretColor(lua_State* L) { Edit(L).SetCaretColor(ReadColor(L));return Self(L); }
int GetCaretColor(lua_State* L) { return Color(L,Edit(L).mCaretColor); }
int SetCaretCycle(lua_State* L) {                                             // 0x993af0
    // The alpha arguments use the color parser and take its low byte.
    auto& edit=Edit(L);
    auto maximum=ReadColor(L,4);
    auto minimum=ReadColor(L,3);
    edit.SetCaretCycle(LuaArgument(L,2).ToNumber(),std::uint8_t(minimum),std::uint8_t(maximum));
    return Self(L);
}
int IsEnabled(lua_State* L) { return Boolean(L,Edit(L).mEnabled); }
int EnableInput(lua_State* L) { Edit(L).EnableInput(true);return Self(L); }
int DisableInput(lua_State* L) { Edit(L).EnableInput(false);return Self(L); }
int SetNewHighlightForegroundColor(lua_State* L) { Edit(L).mHighlightForeground=ReadColor(L);return Self(L); }
int GetHighlightForegroundColor(lua_State* L) { return Color(L,Edit(L).mHighlightForeground); }
int SetNewHighlightBackgroundColor(lua_State* L) { Edit(L).mHighlightBackground=ReadColor(L);return Self(L); }
int GetHighlightBackgroundColor(lua_State* L) { return Color(L,Edit(L).mHighlightBackground); }
int GetFontHeight(lua_State* L) { return Number(L,float(int(Edit(L).GetFontHeight()))); }
int AcquireFocus(lua_State* L) { Edit(L).AcquireFocus();return Self(L); }
int AbandonFocus(lua_State* L) { Edit(L).AbandonKeyboardFocus();return Self(L); }
int SetDropShadow(lua_State* L) { Edit(L).mDropShadow=LuaArgument(L,2).ToBoolean();return Self(L); }
int GetStringAdvance(lua_State* L) { return Number(L,Edit(L).GetStringAdvance(Text(L))); }

using ani_lua::Invoke;
const LuaBinding create{"InternalCreateEdit","InternalCreateEdit(luaobj,parent)",Invoke<InternalCreateEdit>};
const LuaBinding methods[]{
    {"SetNewFont","Edit:SetNewFont(family, pointsize)",Invoke<SetNewFont>},
    {"SetNewForegroundColor","Edit:SetNewForegroundColor(color)",Invoke<SetNewForegroundColor>},
    {"GetForegroundColor","color Edit:GetForegroundColor()",Invoke<GetForegroundColor>},
    {"SetNewBackgroundColor","Edit:SetNewBackgroundColor(color)",Invoke<SetNewBackgroundColor>},
    {"GetBackgroundColor","color Edit:GetBackgroundColor()",Invoke<GetBackgroundColor>},
    {"ShowBackground","Edit:ShowBackground(bool)",Invoke<ShowBackground>},
    {"IsBackgroundVisible","bool Edit:IsBackgroundVisible()",Invoke<IsBackgroundVisible>},
    {"ClearText","Edit:ClearText()",Invoke<ClearText>},
    {"SetText","Edit:SetText(string text)",Invoke<SetText>},
    {"GetText","string Edit:GetText()",Invoke<GetText>},
    {"SetMaxChars","Edit:SetMaxChars(int size)",Invoke<SetMaxChars>},
    {"GetMaxChars","int Edit:GetMaxChars()",Invoke<GetMaxChars>},
    {"SetCaretPosition","SetCaretPosition(int)",Invoke<SetCaretPosition>},
    {"GetCaretPosition","int GetCaretPosition",Invoke<GetCaretPosition>},
    {"ShowCaret","Edit:ShowCaret(bool)",Invoke<ShowCaret>},
    {"IsCaretVisible","bool Edit:IsCaretVisible()",Invoke<IsCaretVisible>},
    {"SetNewCaretColor","Edit:SetNewCaretColor(color)",Invoke<SetNewCaretColor>},
    {"GetCaretColor","color Edit:GetCaretColor()",Invoke<GetCaretColor>},
    {"SetCaretCycle","edit:SetCaretCycle(float seconds, uint32 minAlpha, uint32 maxAlpha)",Invoke<SetCaretCycle>},
    {"IsEnabled","bool Edit:IsEnabled()",Invoke<IsEnabled>},
    {"EnableInput","Edit:EnableInput()",Invoke<EnableInput>},
    {"DisableInput","Edit:Disable()",Invoke<DisableInput>},
    {"SetNewHighlightForegroundColor","SetNewHightlightForegroundColor(color)",Invoke<SetNewHighlightForegroundColor>},
    {"GetHighlightForegroundColor","color GetHighlightForegroundColor()",Invoke<GetHighlightForegroundColor>},
    {"SetNewHighlightBackgroundColor","SetNewHighlightBackgroundColor(color)",Invoke<SetNewHighlightBackgroundColor>},
    {"GetHighlightBackgroundColor","color GetHighlightBackgroundColor()",Invoke<GetHighlightBackgroundColor>},
    {"GetFontHeight","int GetFontHeight()",Invoke<GetFontHeight>},
    {"AcquireFocus","AcquireFocus()",Invoke<AcquireFocus>},
    {"AbandonFocus","AbandonFocus()",Invoke<AbandonFocus>},
    {"SetDropShadow","SetDropShadow(bool)",Invoke<SetDropShadow>},
    {"GetStringAdvance","number Edit:GetAdvance(string) - get the advance of a string using the same font as the control",Invoke<GetStringAdvance>},
};
} // namespace

void MAUI_RegisterEditMethods(lua_State* L) {
    CMauiEdit::RegisterReflection();
    static LuaMetatableFactory factory;                                        // 0x1577e34
    LuaInitGroups groups;
    CScrLuaClassBinder table(groups.user,"moho.edit_methods",factory,"CMauiEdit");
    CScrLuaBaseClassSpec base(groups.user,factory,MauiControlLua::Factory(),
                              "CMauiEdit","derived from CMauiControl");
    CScrLuaBinder global(groups.user,create);
    std::vector<std::unique_ptr<CScrLuaBinder>> bindings;
    for (const auto& fn:methods)
        bindings.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,fn,"CMauiEdit",&factory));
    const int top=lua_gettop(L);
    groups.user.Apply(L);
    lua_settop(L,top);
}
} // namespace Moho
