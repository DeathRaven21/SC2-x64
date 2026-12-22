#include "SkirmishMenu.h"
#include "CustomAIMenu.h"
#include "LuaTable.h"
#include "UISceneNavigation.h"
#include "gpg/Str.h"
#include <cstdlib>

namespace Moho {
std::vector<std::string> SkirmishMenu::ColorFlags(int faction) const {
    std::vector<std::string> paths;
    auto colors=UICustomAI::ReadFactionColors(host.lua,faction,host.reader);
    for (LuaTableIterator it(colors);it;++it) paths.push_back(Text(it.Value(),"ui_flag"));
    return paths;
}

bool SkirmishMenu::HostRow(int row) const {
    if (!Current()) return false;
    GSMGameData game;
    host.session->ReadGame(game);
    // This check counts roster entries in order, including observers and
    // duplicates. The index can differ from the slot stored in an entry.
    int index=0;
    for (const auto& entry:game.mPlayers) {
        if (row==index++) return entry.second.mUnknown10==game.mUnknown40;
    }
    return false;
}

void SkirmishMenu::PlaceDropdown(ui::Element& panel,const ui::Element& anchor,int number) {
    panel.userData=number;
    const int width=host.viewWidth?host.viewWidth:menu->width;
    const int height=host.viewHeight?host.viewHeight:menu->height;
    ui::PlaceTooltip(panel,anchor,{0,0,width,height},true,2);
}

void SkirmishMenu::DropdownArrows(const char* field,const std::string& number,bool open) {
    auto prefix=gpg::STR_Printf("p%s_%s_",number.c_str(),field);
    ui::SetVisibleByName(menu->Layers(),prefix+"downarrow",!open);
    ui::SetVisibleByName(menu->Layers(),prefix+"uparrow",open);
}

void SkirmishMenu::AppendAIChoices(bool includeChoices) {
    auto remove=host.localize?host.localize("skirmish_menu","player_remove"):"player_remove";
    playerList.Append(remove.c_str());
    if (includeChoices && host.catalog)
        for (const auto& ai:host.catalog->AI()) playerList.Append(ai.name.c_str());
}

void SkirmishMenu::AIDropdown(ui::Element& source,const std::string& argument) {
    if (!Current()) return;
    const int number=std::atoi(argument.c_str());
    const int seat=int(unsigned(number)-1);
    GSMGameData game;
    host.session->ReadGame(game);
    const auto it=game.mPlayers.find(static_cast<unsigned char>(seat));
    auto* player=it==game.mPlayers.end()?nullptr:&it->second;
    if (!host.session->Active()) {
        if (player && !player->mUnknown2A && host.customAI && !host.customAI->open)
            host.customAI->Show(true,seat);
        return;
    }
    if (player && (!player->mUnknown2A ||
                   player->mUnknown10==host.session->LocalPlayer().mUnknown10)) {
        if (player->mUnknown2B) SelectPlayer(99999);
        else ShowStarts(player->mUnknown10);
    }
    if (auto* panel=menu->Find("g_name_dropdown")) {
        const bool close=panel->visible || HostRow(seat);
        CloseDropdowns();
        if (close) {
            DropdownArrows("name",argument,false);
            return;
        }
        if (auto* list=menu->Find("lb_name_dropdown")) {
            playerList.element=list;
            playerList.Clear();
            AppendAIChoices(!player || !player->mUnknown2A);
        }
        panel->SetVisible(true);
        PlaceDropdown(*panel,source,number);
    }
    DropdownArrows("name",argument,true);
}

void SkirmishMenu::PlayerDropdown(SkirmishAction action,ui::Element& source,
                                  const std::string& argument) {
    using Action=SkirmishAction;
    const bool color=action==Action::ColorToggle;
    const char* field=color?"color":action==Action::TeamToggle?"team":"faction";
    if (auto* panel=menu->Find(gpg::STR_Printf("g_%s_dropdown",field).c_str())) {
        if (!Current()) return;
        const int number=std::atoi(argument.c_str());
        const int seat=int(unsigned(number)-1);
        GSMPlayerData player;
        host.session->ReadSlot(static_cast<unsigned char>(seat),player);
        auto local=host.session->LocalPlayer();
        const bool editable=seat==local.mUnknown28 || (!player.mUnknown2A && host.session->Active());
        if (!editable || player.mUnknown2B || panel->visible) {
            if (panel->visible) CloseDropdowns();
            return;
        }
        CloseDropdowns();
        if (!color) ShowStarts(player.mUnknown10);
        panel->SetVisible(true);
        if (color) ShowStarts(player.mUnknown10);
        PlaceDropdown(*panel,source,number);
        if (color) {
            GSMPlayerData selected;
            ReadPlayer(seat,selected);
            int index=1;
            for (auto& path:ColorFlags(selected.mUnknown29)) {
                auto* item=menu->Find(gpg::STR_Printf("color_dropdown_%d",index++).c_str());
                if (item) item->style.image.SetTexture(*item,host.device,path.c_str(),host.textures);
            }
        }
    }
    DropdownArrows(field,argument,true);
}
} // namespace Moho
