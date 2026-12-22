#include "SkirmishMenu.h"
#include "CustomAIMenu.h"
#include "UIMap.h"
#include "gpg/Str.h"
#include <algorithm>

namespace Moho {
bool SkirmishMenu::ReadPlayer(int seat,GSMPlayerData& out) const {
    return Current() && UICustomAI::ReadSlot(*host.session,seat,out);
}

void SkirmishMenu::SubmitPlayer(const GSMPlayerData& player) {
    if (host.submitPlayer) host.submitPlayer(player);
    else host.session->SubmitPlayer(player,host.session->LocalPlayer().mUnknown10);
}

void SkirmishMenu::StepStart(int index,bool next) {
    if (!Current()) return;
    GSMGameData game;
    host.session->ReadGame(game);
    const int count=std::min<int>(game.mUnknown80,host.controller?4:8);
    int row=0;
    for (auto& entry:game.mPlayers) {
        auto& player=entry.second;
        // Next uses the seat, previous uses the row in multimap order.
        const int match=next?player.mUnknown28:row;
        ++row;
        if (index!=match) continue;
        if (multiplayer && host.session->LocalPlayer().mUnknown10!=player.mUnknown10 &&
            (!host.session->Active() || player.mUnknown2A)) continue;
        auto& position=player.mUnknown35;
        if (next) position=position>=count-1?0:position+1;
        else position=position?position-1:count;
        SubmitPlayer(player);
    }
}

std::string SkirmishMenu::PositionName(unsigned char index) const {
    auto key=gpg::STR_Printf("pos_%d",index+1);
    return host.localize?host.localize("skirmish_menu",key.c_str()):key;
}

void SkirmishMenu::SelectFlag(const ui::Element& source) {
    if (!Current()) return;
    GSMPlayerData player=host.session->LocalPlayer();
    if (host.session->Active()) {
        GSMGameData game;
        host.session->ReadGame(game);
        if (auto* chosen=GameSessionManager::FindPlayer(game,localIndex)) player=*chosen;
    }
    if (multiplayer && (player.mUnknown2A?player.mUnknown2D:
                        !host.session->Active() || host.session->LocalPlayer().mUnknown2D)) return;
    player.mUnknown35=static_cast<unsigned char>(source.selectionIndex);
    SubmitPlayer(player);
}

void SkirmishMenu::MuteToggle(const ui::Element& source) {
    if (!Current()) return;
    const int row=source.selectionIndex;
    GSMPlayerData player;
    ReadPlayer(int(unsigned(row)-1),player);
    if (host.session->LocalPlayer().mUnknown10==player.mUnknown10) return;
    auto& muted=ui::MapSlot<8>(slots,row);
    muted=!muted;
    if (menu) Visible(gpg::STR_Printf("p%d_micmuted",row).c_str(),muted);
    if (host.setMuted) host.setMuted(player.mUnknown10,muted);
}

void SkirmishMenu::ToggleVoice() {
    voice=!voice;
    if (host.recording) host.recording(voice);
    VoiceButton();
}

void SkirmishMenu::SetPlayerReady(const ui::Element& source) {
    if (!Current()) return;
    GSMPlayerData player;
    ReadPlayer(source.selectionIndex,player);
    if (source.selectionIndex!=host.session->LocalPlayer().mUnknown28) return;
    player.mUnknown2D=!source.checked;
    SubmitPlayer(player);
}

void SkirmishMenu::SelectPlayer(unsigned player) {
    localIndex=player;
    ShowStarts(localIndex);
}

void SkirmishMenu::ObserveButton() {
    if (!Current()) return;
    const auto& player=host.session->LocalPlayer();
    if (player.mUnknown2B) SelectPlayer(player.mUnknown10);
    else if (localIndex==player.mUnknown10) SelectPlayer(99999);
    if (host.observe) host.observe();
    else {
        unsigned reason=0;
        host.session->RequestObserve(reason);
    }
}

void SkirmishMenu::SelectAvatar(const ui::Element& source) {
    if (!Current()) return;
    GSMPlayerData player;
    ReadPlayer(source.selectionIndex,player);
    if (player.mUnknown2A && host.session->LocalPlayer().mUnknown10!=player.mUnknown10) {
        if (host.showProfile) host.showProfile(player.mId);
    } else if (player.mUnknown2A || host.session->Active()) {
        SelectPlayer(player.mUnknown10);
    }
}
} // namespace Moho
