#include "SkirmishMenu.h"
#include "UIMap.h"
#include "UISceneNavigation.h"
#include "UISceneRadio.h"
#include "gpg/ByteString.h"
#include "gpg/Str.h"
#include <array>

namespace Moho {
namespace {
constexpr auto blank="/textures/ui/common/pc/frontend/blank.dds";
constexpr auto hover="/textures/ui/common/pc/frontend/skirmish/hover_startring.dds";
constexpr auto white="/textures/ui/common/pc/frontend/skirmish/teamcolors/tc_white.dds";
constexpr auto full="/textures/ui/common/pc/frontend/skirmish/teamcolors/tc_full.dds";
constexpr const char* factions[]{"uef","cybran","illuminate","random"};
} // namespace

void SkirmishMenu::DesktopRoster(const GSMGameData& game) {
    auto find=[&](const char* pattern,int number) {
        return menu->Find(gpg::STR_Printf(pattern,number).c_str());
    };
    auto show=[&](const char* pattern,int number,bool visible) {
        ui::SetVisibleByName(menu->Layers(),gpg::STR_Printf(pattern,number),visible);
    };
    auto showPosition=[&](int position,bool visible,const char* path,const std::string& label) {
        auto* background=find("topdown%d_posbg",position);
        if (!background) return;
        background->SetVisible(visible);
        if (!visible) return;
        RosterTexture(background,path);
        if (auto* team=find("topdown_team%d",position)) RosterLabel(*team,label,false);
    };
    for (int i=1;i<=game.mUnknown24;++i) {
        showPosition(i,true,white,"");
        if (auto* image=find("topdown%d_img",i)) {
            RosterTexture(image,blank);
            image->SetVisible(true);
        }
    }

    const ui::SceneRadio fallback;
    const auto& toggle=host.readyToggle?*host.readyToggle:fallback;
    std::array<bool,256> occupied{};
    unsigned char highlighted=static_cast<unsigned char>(99999);
    for (const auto& entry:game.mPlayers) {
        const auto& player=entry.second;
        const int row=player.mUnknown28+1;
        occupied[player.mUnknown28]=true;
        const auto position=player.mUnknown35;
        const auto id=player.mUnknown10;
        const bool human=player.mUnknown2A;
        const bool observer=human && player.mUnknown2B;
        auto* team=find("p%d_team",row);
        auto* color=find("p%d_color",row);
        auto* ready=find("p%d_ready",row);
        auto* faction=find("p%d_faction",row);
        auto* nameLabel=find("p%d_name",row);
        auto* ring=find("topdown%d_img",position+1);
        ui::Element* buttons[]{find("p%d_team_bg_p",row),find("p%d_color_bg_p",row),
                               find("p%d_faction_bg_p",row)};
        auto enable=[&](bool value) {
            for (auto* button:buttons) if (button) {
                button->enabled=value;
                if (host.refresh) host.refresh(*button);
            }
        };
        show("g_player%d",row,true);
        if (id==localIndex) {
            if (nameLabel) nameLabel->style.color=0xffffbf5a;
            RosterTexture(ring,hover);
            highlighted=position;
        } else {
            if (nameLabel) nameLabel->style.color=0xffffffff;
            if (position!=highlighted) RosterTexture(ring,blank);
        }
        if (nameLabel) RosterLabel(*nameLabel,PlayerLabel(player),true);
        if (human) {
            if (team) team->SetVisible(!observer);
            if (color) color->SetVisible(!observer);
            if (observer) {
                if (ready) toggle.Select(*ready,true);
                enable(false);
            } else {
                if (ready) ready->SetVisible(true);
                enable(true);
                if (ready) toggle.Select(*ready,false);
            }
        } else if (host.session->Active()) enable(true);
        if (team) RosterLabel(*team,player.mUnknown24==-1?" ":gpg::STR_Printf("%d",player.mUnknown24),false);
        Visible(gpg::STR_Printf("p%d_host",row).c_str(),id==game.mUnknown40);
        const unsigned race=player.mUnknown34?3:player.mUnknown29;
        const bool named=player.mUnknown34 || player.mUnknown29<3;
        if (observer) RosterTexture(faction,"/textures/ui/common/pc/frontend/common/icon_observe.dds");
        else if (named) {
            auto path=gpg::STR_Printf("/textures/ui/common/pc/frontend/skirmish/faction_%s.dds",factions[race]);
            RosterTexture(faction,path.c_str());
        } else if (race==255 && faction) faction->SetVisible(false);
        auto flag=ColorFlag(player.mUnknown29,player.mUnknown1C);
        if (!flag.empty()) RosterTexture(color,flag.c_str());
        float ping=host.ping?host.ping(id):-1.f;
        if (auto* label=find("p%d_ping",row))
            RosterLabel(*label,ping==-1.f?"-":gpg::STR_Printf("%0.0f",double(ping)),false);
        Visible(gpg::STR_Printf("p%d_micmuted",row).c_str(),false);
        Visible(gpg::STR_Printf("p%d_micon",row).c_str(),false);
        ui::MapSlot<8>(slots,row)=false;
        ShowSpeaker(player);
        ui::MapSlot<8>(levels,player.mUnknown28)=3;
        voiceElapsed=1.5f;
        auto* avatar=find("p%d_avatar",row);
        if (!human) {
            Visible(gpg::STR_Printf("p%d_mic",row).c_str(),false);
            if (ready) ready->SetVisible(false);
            if (named) {
                auto path=gpg::STR_Printf("/textures/ui/common/pc/frontend/temp_avatars/%savatar.dds",factions[race]);
                RosterTexture(avatar,path.c_str());
            } else if (race==255 && avatar) avatar->SetVisible(false);
        } else {
            // Both Select calls notify. The second uses the current ready
            // bit and refreshes again after disabling remote checkboxes.
            if (ready) {
                toggle.Select(*ready,observer || player.mUnknown2D);
                ready->enabled=!observer;
                toggle.Refresh(*ready);
            }
            enable(!player.mUnknown2D || !multiplayer);
            if (ready && id!=host.session->LocalPlayer().mUnknown10) {
                ready->enabled=false;
                toggle.Refresh(*ready);
            }
            if (avatar && (!host.applyAvatar || !host.applyAvatar(*avatar,player.mId)))
                RosterTexture(avatar,"/textures/ui/common/pc/frontend/temp_avatar.dds");
        }
        for (auto* type:{"team","color","faction","name"})
            ui::SetVisibleByName(menu->Layers(),gpg::STR_Printf("p%d_%s_downarrow",row,type),!observer);
        for (auto* type:{"team","color","faction","name"})
            ui::SetVisibleByName(menu->Layers(),gpg::STR_Printf("p%d_%s_uparrow",row,type),false);
        show("p%d_empty",row,false);
        for (auto* type:{"team","color","faction"}) {
            auto key=gpg::STR_Printf("p%d_%s_bg",row,type);
            ui::SetVisibleByName(menu->Layers(),key,false);
            ui::SetVisibleByName(menu->Layers(),key+"_p",true);
        }
    }

    // Each additional player at a fixed start replaces its normal flag
    // with the shared-position art and clears the team label.
    const bool fixed=!gpg::ByteString::StartsWithNoCase(game.mSpawn.c_str(),"random");
    std::array<unsigned,256> used{};
    for (const auto& entry:game.mPlayers) {
        const auto& player=entry.second;
        if (player.mUnknown2B) continue;
        const auto position=player.mUnknown35;
        if (++used[position]>1 || !fixed) showPosition(position+1,fixed,full,"");
        else {
            auto flag=ColorFlag(player.mUnknown29,player.mUnknown1C);
            showPosition(position+1,true,flag.c_str(),gpg::STR_Printf("%d",player.mUnknown24));
        }
    }
    const auto count=map?map->starts.size():0;
    for (std::size_t i=0;i<count && i<used.size();++i)
        if (!used[i]) showPosition(int(i)+1,fixed,white,"");
    if (count<8) HidePositions(int(count)+1);
    ShowStarts(localIndex);
    for (int i=1;i<=8;++i) if (!occupied[i-1]) {
        show("g_player%d",i,false);
        if (multiplayer || i<=game.mUnknown80) {
            show("p%d_empty",i,true);
            show("p%d_name_downarrow",i,true);
        }
    }
    if (multiplayer) {
        Visible("label_title_ping",true);
        Visible("label_title_ready",true);
    } else for (auto* key:{"_ping","_ready","_mic"}) ui::SetVisibleByName(menu->Layers(),key,false);
}
} // namespace Moho
