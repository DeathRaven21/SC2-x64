#include "SkirmishMenu.h"
#include "gpg/ByteString.h"
#include "gpg/Str.h"
#include <array>

namespace Moho {
void SkirmishMenu::ShowStarts(unsigned selected) {
    if (host.showStarts) return host.showStarts(selected);
    if (!active || !Current() || host.controller || !menu) return;
    GSMGameData game;
    host.session->ReadGame(game);
    constexpr auto blank="/textures/ui/common/pc/frontend/blank.dds";
    constexpr auto hover="/textures/ui/common/pc/frontend/skirmish/hover_startring.dds";
    auto image=[&](int pos) {
        return menu->Find(gpg::STR_Printf("topdown%d_img",pos+1).c_str());
    };
    auto texture=[&](ui::Element& e,const char* path) {
        e.style.image.SetTexture(e,host.device,path,host.textures);
    };
    for (int j=0;j<game.mUnknown24;++j)
        if (auto* ring=image(j)) texture(*ring,blank);

    // Counts are indexed by the byte in each player. Observers never
    // contribute to a duplicate, even when their start is in the map.
    std::array<unsigned,256> count{};
    for (const auto& entry:game.mPlayers) {
        const auto& player=entry.second;
        if (!player.mUnknown2B) ++count[player.mUnknown35];
    }
    const bool random=gpg::ByteString::StartsWithNoCase(game.mSpawn.c_str(),"random");
    unsigned char highlighted=static_cast<unsigned char>(99999);
    for (const auto& entry:game.mPlayers) {
        const auto& player=entry.second;
        auto* label=menu->Find(gpg::STR_Printf("p%d_name",player.mUnknown28+1).c_str());
        const auto pos=player.mUnknown35;
        auto* ring=image(pos);
        if (player.mUnknown10==selected) {
            if (!player.mUnknown2B && pos<game.mUnknown80) {
                localIndex=selected;
                if (label) label->style.color=0xffffbf5a;
                if (ring) {
                    highlighted=pos;
                    texture(*ring,hover);
                }
                continue;
            }
            localIndex=99999;
        }
        bool conflict=pos>=game.mUnknown80 || (count[pos]>1 && !random);
        if (label) label->style.color=conflict && !player.mUnknown2B?0xffff0000:0xffffffff;
        if (ring && pos!=highlighted) texture(*ring,blank);
    }
}

void SkirmishMenu::ApplyPlayer(const GSMPlayerData& player) {
    if (!Current()) return;
    if (player.mUnknown2A || !player.mDifficulty.empty()) return SubmitPlayer(player);
    RemovePlayer(player);
}

void SkirmishMenu::RemovePlayer(const GSMPlayerData& player) {
    names.Release(player.mUnknown29,player.mUnknown40.c_str());
    if (localIndex==player.mUnknown10) {
        const auto& local=host.session->LocalPlayer();
        SelectPlayer(local.mUnknown2B?99999:local.mUnknown10);
    }
    unsigned reason=0;
    host.session->RemovePlayer(player,reason);
}
} // namespace Moho
