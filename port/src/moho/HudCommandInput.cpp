#include "HudCommandInput.h"
#include "HudCommandNames.h"
#include "LuaTable.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
bool HudCommandInput::Button(const MauiEvent& event) const {
    // D-pad and face-button arrays are ordered up, left, right, down.
    // Both banks display the assignment on press and use it on release.
    unsigned index;
    switch (event.button) {
    case EMJB_DPadUp:    index=0;break;
    case EMJB_DPadLeft:  index=1;break;
    case EMJB_DPadRight: index=2;break;
    case EMJB_DPadDown:  index=3;break;
    case EMJB_Y:         index=4;break;
    case EMJB_X:         index=5;break;
    case EMJB_B:         index=6;break;
    case EMJB_A:         index=7;break;
    default: return true;
    }
    auto& slot=layout.directions[index];
    if (event.type==MET_JoystickButtonPress && preview)                         // 0xbc6480, 0xbc64a0
        preview(slot.command,slot.ability);
    else if (event.type==MET_JoystickButtonRelease && activate)                 // 0xbc5d60, 0xbc5d80
        activate(slot.command,slot.ability);
    return true;
}

std::string HudCommandInput::Icon(const LuaObject& orders,unsigned command) {
    auto names=HudCommandNames(command);
    if (names.empty() || !LuaIsTable(orders)) return {};
    auto order=LuaRawField(orders,names.front().c_str());
    if (!LuaIsTable(order)) return {};
    auto id=LuaRawField(order,"bitmapId");
    if (!id.Push()) return {};
    std::string result;
    if (auto* bitmap=lua_tostring(id.State(),-1))
        result=std::string("/textures/ui/common/icons/orders/360_hd_")+bitmap+"_u.dds";
    lua_pop(id.State(),1);
    return result;
}
} // namespace Moho::ui
