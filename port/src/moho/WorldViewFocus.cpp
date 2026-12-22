#include "WorldViewFocus.h"
#include "CameraDragger.h"
#include "HudCommandNames.h"
#include "LuaTable.h"
#include <algorithm>
extern "C" {
#include <lua.h>
}

namespace Moho {
void WorldViewFocus::Lose(lua_State* L,WorldPointer& pointer) {
    if (!active) return;
    active=false;
    saved=GetUserCommandMode(L);
    if (saved.name=="order" && LuaIsTable(saved.data)) EndUserCommandMode(L);
    else Clear();
    pointer.Capture(nullptr,false);
}

void WorldViewFocus::Gain(lua_State* L,bool controller) {
    if (active) return;
    active=true;
    if (LuaIsTable(GetUserCommandMode(L).data) || !LuaIsTable(saved.data)) return;
    StartUserCommandMode(L,saved);
    if (AllowEndMode(L,false,controller)) EndUserCommandMode(L);
}

bool WorldViewFocus::AllowEndMode(lua_State* L,bool request,bool controller) {
    if (request) {
        if (!active) Clear();
        return true;
    }
    auto mode=GetUserCommandMode(L);
    if (mode.name!="order" || !LuaIsTable(mode.data) || controller) return true;
    auto name=LuaRawField(mode.data,"name");
    if (!name.Push()) return true;
    ERuleBPUnitCommandCaps cap=RULEUCC_Invalid;
    auto ref=gpg::REF_Make(&cap);
    if (auto* text=lua_tostring(L,-1)) ref.mType->SetLexical(ref,text);
    lua_pop(L,1);
    auto& panel=ui::hudCommands;
    if (panel.common&unsigned(cap)) return false;
    auto names=ui::HudCommandNames(unsigned(cap));
    if (names.empty()) return true;
    return std::find(panel.buttons.begin(),panel.buttons.end(),names.front())==panel.buttons.end();
}
} // namespace Moho
