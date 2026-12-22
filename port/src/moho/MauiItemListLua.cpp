#include "MauiItemList.h"
#include "MauiChildLua.h"
#include "ScriptColor.h"

namespace Moho {
namespace {
CMauiItemList& List(lua_State* L) { return *ani_lua::Require<CMauiItemList>(L); }
int Self(lua_State* L) { lua_settop(L,1);return 1; }
int Number(lua_State* L,float n) { lua_pushnumber(L,n);return 1; }
int Boolean(lua_State* L,bool b) { lua_pushboolean(L,b);return 1; }
const char* Text(lua_State* L,int index) {
    auto* s=LuaArgument(L,index).ToString();
    if (!s) throw LuaRuntimeError("Expected a string");
    return s;
}

int SetNewFont(lua_State* L) {
    auto& list=List(L);
    auto* family=Text(L,2);
    auto font=CD3DFont::Get(LuaArgument(L,3).ToInteger(),family);
    if (!font) { lua_pushnil(L);return 1; }
    list.SetFont(std::move(font));
    return Self(L);
}
int SetNewColors(lua_State* L) {
    auto& list=List(L);
    for (int i=0;i<6;++i) {
        // Absent slots reach a null stack cell on x86. Preserve the previous
        // channel for both an omitted argument and an explicit nil on x64.
        if (!lua_isnoneornil(L,2+i)) list.mColors[i]=SCR_Color(LuaObject(L,2+i));
    }
    return Self(L);
}
int GetItem(lua_State* L) {
    auto& list=List(L);
    // GetItem uses an x87 signed qword conversion followed by a low 32-bit
    // index. Other list methods use a direct 32-bit conversion.
    const float value=LuaArgument(L,2).ToNumber();
    int index=value>=-0x1p63f && value<0x1p63f ? int(std::int64_t(value)):0;
    if (unsigned(index)>=list.mItems.size()) throw LuaRuntimeError("Item index out of range");
    lua_pushstring(L,list.GetItem(index).c_str());
    return 1;
}
int AddItem(lua_State* L) {
    List(L).AddItem(Text(L,2));
    return Self(L);
}
int ModifyItem(lua_State* L) {
    auto& list=List(L);
    int index=LuaArgument(L,2).ToInteger();
    if (index>=0) {
        if (index>=list.GetItemCount()) throw LuaRuntimeError("Item index out of range");
        list.ModifyItem(index,Text(L,3));
    }
    return Self(L);
}
int DeleteItem(lua_State* L) {
    auto& list=List(L);
    int index=LuaArgument(L,2).ToInteger();
    if (index>=0) list.DeleteItem(index);
    return Self(L);
}
int DeleteAllItems(lua_State* L) { List(L).DeleteAllItems();return Self(L); }
int GetSelection(lua_State* L) { return Number(L,float(List(L).GetSelection())); }
int SetSelection(lua_State* L) {
    auto& list=List(L);
    int index=LuaArgument(L,2).ToInteger();
    if (index>=0) list.SetSelection(index);
    return Self(L);
}
int GetItemCount(lua_State* L) { return Number(L,float(List(L).GetItemCount())); }
int Empty(lua_State* L) { return Boolean(L,List(L).Empty()); }
int ScrollToTop(lua_State* L) { List(L).ScrollToTop();return 0; }
int ScrollToBottom(lua_State* L) { List(L).ScrollToBottom();return 0; }
int ShowItem(lua_State* L) {
    auto& list=List(L);
    int index=LuaArgument(L,2).ToInteger();
    if (index>=0) list.ShowItem(index);
    return 0;
}
int GetTopRowIndex(lua_State* L) { return Number(L,float(List(L).GetTopRowIndex())); }
int GetRowHeight(lua_State* L) { return Number(L,List(L).GetRowHeight()); }
int GetStringAdvance(lua_State* L) { return Number(L,List(L).GetStringAdvance(Text(L,2))); }
int ShowMouseoverItem(lua_State* L) { List(L).ShowMouseoverItem(LuaArgument(L,2).ToBoolean());return 0; }
int ShowSelection(lua_State* L) { List(L).ShowSelection(LuaArgument(L,2).ToBoolean());return 0; }
int NeedsScrollBar(lua_State* L) { return Boolean(L,List(L).NeedsScrollBar()); }
int SetMaxExternalLeading(lua_State* L) { List(L).SetMaxExternalLeading(LuaArgument(L,2).ToNumber());return 0; }

using ani_lua::Invoke;
const LuaBinding methods[]{
    {"SetNewFont","ItemList:SetNewFont(family, pointsize) -- set the font to use in this ItemList control",Invoke<SetNewFont>},
    {"SetNewColors","ItemList:SetNewColors(foreground, background, selected_foreground, selected_background)",Invoke<SetNewColors>},
    {"GetItem","item = ItemList:GetItem(index)",Invoke<GetItem>},
    {"AddItem","itemlist = ItemList:AddItem('newitem')\nAdd an new item to an itemlist. The new item must be a string.\nReturns the itemlist itself so you can chain calls.",Invoke<AddItem>},
    {"ModifyItem","itemlist = ItemList:ModifyItem(index, string)",Invoke<ModifyItem>},
    {"DeleteItem","itemlist = ItemList:DeleteItem(index)",Invoke<DeleteItem>},
    {"DeleteAllItems","itemlist = ItemList:DeleteAllItems()",Invoke<DeleteAllItems>},
    {"GetSelection","index = ItemList:GetSelection()",Invoke<GetSelection>},
    {"SetSelection","ItemList:SetSelection(index)",Invoke<SetSelection>},
    {"GetItemCount","int ItemList:GetItemCount()",Invoke<GetItemCount>},
    {"Empty","bool ItemList:Empty()",Invoke<Empty>},
    {"ScrollToTop","ItemList:ScrollToTop()",Invoke<ScrollToTop>},
    {"ScrollToBottom","ItemList:ScrollToBottom()",Invoke<ScrollToBottom>},
    {"ShowItem","ItemList:ShowItem(index)",Invoke<ShowItem>},
    {"GetTopRowIndex","float ItemList:GetTopRowIndex()",Invoke<GetTopRowIndex>},
    {"GetRowHeight","float ItemList:GetRowHeight()",Invoke<GetRowHeight>},
    {"GetStringAdvance","number ItemList:GetAdvance(string) - get the advance of a string using the same font as the control",Invoke<GetStringAdvance>},
    {"ShowMouseoverItem","ShowMouseoverItem(bool) - enable or disable the showing of the mouseover item",Invoke<ShowMouseoverItem>},
    {"ShowSelection","ShowSelection(bool) - enable or disable the highlighting of the selected item",Invoke<ShowSelection>},
    {"NeedsScrollBar","bool NeedsScrollBar() - returns true if a scrollbar is needed, else false",Invoke<NeedsScrollBar>},
    {"SetMaxExternalLeading","SetMaxExternalLeading(float) - max space between items",Invoke<SetMaxExternalLeading>},
};
} // namespace
void MAUI_RegisterItemListMethods(lua_State* L) {
    maui_lua::RegisterChildMethods<CMauiItemList>(L,"CMauiItemList","moho.item_list_methods",
        "InternalCreateItemList","InternalCreateItemList(luaobj,parent) -- for internal use by CreateItemList()",
        methods,std::size(methods));
}
} // namespace Moho
