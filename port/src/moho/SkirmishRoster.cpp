#include "SkirmishMenu.h"
#include "UILabelLines.h"
#include "gpg/Str.h"
#include <cstdlib>

namespace Moho {
void SkirmishMenu::RefreshPlayers() {
    if (host.refreshPlayers) return host.refreshPlayers();
    if (!menu || !Current()) return;
    GSMGameData game;
    host.session->ReadGame(game);
    if (host.controller) ControllerRoster(game);
    else DesktopRoster(game);
}

void SkirmishMenu::RosterTexture(ui::Element* item,const char* path) {
    if (item) item->style.image.SetTexture(*item,host.device,path,host.textures);
}

void SkirmishMenu::RosterLabel(ui::Element& item,const std::string& text,bool truncate) {
    if (truncate && host.measureText) {
        auto measure=[&](const char* value) { return host.measureText(item,value); };
        const int width=int(unsigned(item.rect.x1)-unsigned(item.rect.x0));
        ui::LabelLines label;
        label.SetText(text,nullptr,true,width,item.style.wrap,measure);
        item.style.text=std::move(label.text);
    } else item.style.text=text;
}

std::string SkirmishMenu::PlayerLabel(const GSMPlayerData& player) const {
    if (player.mUnknown2A) return player.mUnknown40.c_str();
    auto label=host.catalog?host.catalog->AIName(player.mDifficulty.c_str()):std::string{};
    const auto& options=player.mUnknown94;
    auto option=[&](const char* key) {
        auto it=options.find(key);
        return it==options.end()?"":it->second.c_str();
    };
    if (player.mDifficulty=="Custom") {
        const char* archetype=option("aiarchetype");
        const float build=float(std::atof(option("aibuildbonus"))*100.);
        const float income=float(std::atof(option("airesourcebonus"))*100.);
        return gpg::STR_Printf("%s (%c%c/%.0f/%.0f)",label.c_str(),archetype[0],
                               archetype[0]?archetype[1]:0,double(build),double(income));
    }
    if (!options.empty()) return gpg::STR_Printf("%s (%s)",label.c_str(),option("aiarchetype"));
    return label;
}

void SkirmishMenu::ControllerRoster(const GSMGameData& game) {
    auto settings=ControllerUI();
    auto find=[&](const char* pattern,int number) {
        return menu->Find(gpg::STR_Printf(pattern,number).c_str());
    };
    for (int i=1;i<=4;++i) {
        if (auto* pos=find("p%d_posbg",i)) pos->SetVisible(false);
        if (auto* bg=find("topdown%d_posbg",i)) SetPositionTexture(*bg,settings,false);
    }
    bool occupied[256]{};
    for (const auto& entry:game.mPlayers) {
        const auto& player=entry.second;
        int row=player.mUnknown28+1;
        occupied[player.mUnknown28]=true;
        if (auto* item=find("p%d_name",row)) {
            const bool shorten=player.mUnknown2A || player.mDifficulty=="Custom" || !player.mUnknown94.empty();
            RosterLabel(*item,PlayerLabel(player),shorten);
            if (player.mUnknown2A) {
                bool local=player.mUnknown10==host.session->LocalPlayer().mUnknown10;
                item->style.color=local?0xffffe6a3:0xffffffff;
            }
        }
        const unsigned faction=player.mUnknown29;
        if (auto* icon=find("p%d_faction",row)) {
            icon->SetVisible(true);
            constexpr const char* ids[]{"uef","cybran","illuminate","random"};
            if (player.mUnknown34 || faction<3) {
                auto id=ids[player.mUnknown34?3:faction];
                auto path=gpg::STR_Printf("/textures/ui/common/360/hd/skirmish/faction_%s.dds",id);
                RosterTexture(icon,path.c_str());
            } else if (faction==255) icon->SetVisible(false);
        }
        if (auto* position=find("p%d_pos",row)) {
            position->SetVisible(true);
            RosterLabel(*position,PositionName(player.mUnknown35),false);
        }
        bool selected=controllerRow==row+3;
        if (auto* background=find("p%d_posbg",row)) {
            bool editable=player.mUnknown2A?player.mUnknown10==host.session->LocalPlayer().mUnknown10:
                                           host.session->Active();
            SetSeatTexture(*background,selected && editable);
        }
        if (selected) if (auto* ring=find("topdown%d_posbg",player.mUnknown35+1))
            SetPositionTexture(*ring,settings,true);
        if (auto* team=find("p%d_team",row)) {
            team->SetVisible(faction!=255);
            if (faction!=255)
                RosterLabel(*team,player.mUnknown24==-1?" ":gpg::STR_Printf("%d",player.mUnknown24),false);
        }
        auto flag=ColorFlag(int(faction),player.mUnknown1C);
        if (!flag.empty()) if (auto* color=find("p%d_color",row)) {
            RosterTexture(color,flag.c_str());
            color->SetVisible(true);
        }
        if (!multiplayer) {
            if (auto* mic=find("p%d_mic",row)) mic->SetVisible(false);
            if (auto* muted=find("p%d_micmuted",row)) muted->SetVisible(false);
        }
    }
    // The controller's unassigned pass at 0xc730d9 stops after row three.
    for (int row=1;row<=3;++row) if (!occupied[row-1]) {
        if (auto* item=find("p%d_name",row)) {
            auto label=host.localize?host.localize("skirmish_menu","player_unassigned"):"player_unassigned";
            RosterLabel(*item,label,true);
        }
        for (auto* field:{"faction","team","color","posbg","pos","mic","micmuted"})
            if (auto* item=menu->Find(gpg::STR_Printf("p%d_%s",row,field).c_str()))
                item->SetVisible(false);
    }
}
} // namespace Moho
