#include "SkirmishMenu.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "UISceneButton.h"
#include "gpg/Str.h"

namespace Moho {
LuaObject SkirmishMenu::ControllerUI() const {
    if (!host.lua) return {};
    auto settings=LuaImportedField(host.lua,"/lua/ui/frontendsettings.lua","frontend_settings");
    return LuaRawField(settings,"ui");
}

void SkirmishMenu::SetPositionTexture(ui::Element& item,const LuaObject& settings,bool selected) {
    auto path=Text(settings,selected?"skirmish_pos_focus":"skirmish_pos");
    item.style.image.SetTexture(item,host.device,path.c_str(),host.textures);
}

void SkirmishMenu::SetSeatTexture(ui::Element& item,bool selected) {
    auto* path=selected?"/textures/ui/common/360/hd/skirmish/map_posbg_o.dds":
                        "/textures/ui/common/360/hd/skirmish/map_posbg_u.dds";
    item.style.image.SetTexture(item,host.device,path,host.textures);
    item.SetVisible(true);
}

void SkirmishMenu::ClearSelection() {
    if (!menu) return;
    for (const char* pattern:{"set%d_bg","p%d_bg"}) {
        for (int row=1;row<=4;++row) {
            auto* bg=menu->Find(gpg::STR_Printf(pattern,row).c_str());
            if (bg) ui::SetButtonState(*bg,0,host.refresh);
        }
    }
}

void SkirmishMenu::SelectSetting(int index) {
    if (!menu || unsigned(index)>=4) return;
    ClearSelection();
    controllerRow=index;
    if (auto* bg=menu->Find(gpg::STR_Printf("set%d_bg",index+1).c_str())) {
        controllerFocus=bg;
        ui::SetButtonState(*bg,1,host.refresh);
    }
    auto* context=menu->Find("g_context_a");
    if (!context) return;
    context->SetVisible(index==3);
    if (index==3) if (auto* label=menu->Find("label_a_context"))
        label->style.text=host.localize?host.localize("skirmish_menu","show_exclusions"):"show_exclusions";
}

void SkirmishMenu::SelectSeat(int row) {
    if (!menu || !Current()) return;
    auto settings=ControllerUI();
    auto find=[&](const char* pattern,int number) {
        return menu->Find(gpg::STR_Printf(pattern,number).c_str());
    };
    for (int i=1;i<=4;++i) {
        if (auto* seat=find("p%d_posbg",i)) seat->SetVisible(false);
        if (auto* ring=find("topdown%d_posbg",i)) SetPositionTexture(*ring,settings,false);
    }
    if (row>=1 && row<=4) controllerRow=row+3;
    ClearSelection();
    if (auto* group=find("g_name_%d",row)) controllerFocus=group;
    if (auto* bg=find("p%d_bg",row)) ui::SetButtonState(*bg,1,host.refresh);

    GSMGameData game;
    host.session->ReadGame(game);
    for (const auto& entry:game.mPlayers) {
        const auto& player=entry.second;
        const bool selected=player.mUnknown28==controllerRow-4;
        if (auto* seat=find("p%d_posbg",player.mUnknown28+1)) {
            bool editable=player.mUnknown2A?player.mUnknown10==host.session->LocalPlayer().mUnknown10:
                                           host.session->Active();
            SetSeatTexture(*seat,selected && editable);
        }
        if (selected) if (auto* ring=find("topdown%d_posbg",player.mUnknown35+1))
            SetPositionTexture(*ring,settings,true);
    }
    auto* context=menu->Find("g_context_a");
    if (!context) return;
    context->SetVisible(true);
    auto* label=menu->Find("label_a_context");
    if (!label) return;
    const char* key="player_options";
    if (multiplayer) {
        GSMPlayerData player;
        if (host.session->ReadSlot(static_cast<unsigned char>(unsigned(row)-1),player) && player.mUnknown2A) {
            if (player.mUnknown10!=host.session->LocalPlayer().mUnknown10) key="view_gamercard";
        } else if (!host.session->Active()) {
            context->SetVisible(false);
            return;
        }
    }
    label->style.text=host.localize?host.localize("skirmish_menu",key):key;
}
} // namespace Moho
