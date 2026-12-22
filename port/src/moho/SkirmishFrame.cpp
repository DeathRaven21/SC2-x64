#include "SkirmishMenu.h"
#include "UIMap.h"
#include "UISceneButton.h"
#include "gpg/Str.h"

namespace Moho {
void SkirmishMenu::ReturnToMenu(bool* pending) {
    if (Current()) {
        if (host.requestTrim) host.requestTrim();
        else host.session->RequestTrim();
    }
    if (pending) {
        std::lock_guard guard(listeners->lock);
        *pending=false;
    }
    Close();
    if (host.mainMenu) host.mainMenu(true);
}

void SkirmishMenu::Leave() { ReturnToMenu(nullptr); }

void SkirmishMenu::Update(float elapsed) {
    // Only the highest priority pending notification is handled this frame.
    bool* pending=nullptr;
    bool launch=false;
    {
        std::lock_guard guard(listeners->lock);
        if (connectionLost) pending=&connectionLost;
        else if (kicked) pending=&kicked;
        else if (launchPending) {
            launchPending=false;
            launch=true;
        }
    }
    if (pending) {
        ReturnToMenu(pending);
        auto* key=pending==&connectionLost?"multiplayer_ConnectionLostFromMatch":"multiplayer_kicked";
        auto ok=host.localize?host.localize(nullptr,"dialog_ok"):"dialog_ok";
        auto message=host.localize?host.localize("multiplayer_general",key):key;
        Warning(message,ok);
        return;
    }
    if (launch) {
        if (Current()) {
            if (host.launchSession) host.launchSession(true);
            else host.session->Launch(true);
        }
        return;
    }
    if (refreshSlots || refreshMap) {
        RefreshPlayers();
        SyncMap();
        if (!Current()) return;
        GSMGameData game;
        host.session->ReadGame(game);
        DisplayOptions(game);
        refreshSlots=false;
        ShowExclusionsMark();
        refreshMap=false;
    }
    UpdateStatus(elapsed);
}

void SkirmishMenu::ShowExclusionsMark() {
    if (!host.controller || !Current()) return;
    GSMGameData game;
    host.session->ReadGame(game);
    if (menu) Visible("set4_check",!game.mOptions.empty());
}

void SkirmishMenu::Microphone(const GSMPlayerData& player,bool speaking) {
    if (!menu) return;
    const int seat=player.mUnknown28+1;
    auto* mic=menu->Find(gpg::STR_Printf("p%d_mic",seat).c_str());
    auto* muted=speaking?menu->Find(gpg::STR_Printf("p%d_micmuted",seat).c_str()):nullptr;
    const bool available=host.hasVoice && host.hasVoice(player.mUnknown10) && player.mUnknown2A;
    if (mic) mic->SetVisible(available);
    if (available) {
        constexpr auto off="/textures/ui/common/pc/frontend/common/mic_off.dds";
        constexpr auto on="/textures/ui/common/pc/frontend/common/mic_on.dds";
        constexpr auto mute="/textures/ui/common/pc/frontend/common/mic_mute.dds";
        auto* over=speaking?on:mute;
        if (mic) ui::SetButtonTextures(*mic,speaking?on:off,over,over,off,host.prepare,host.refresh);
    }
    if (muted) muted->SetVisible(available && host.muted && host.muted(player.mUnknown10));
}

void SkirmishMenu::ShowSpeaker(const GSMPlayerData& player) {
    Microphone(player,true);
}

void SkirmishMenu::Speaking(unsigned id) {
    if (!multiplayer || !Current()) return;
    GSMGameData game;
    host.session->ReadGame(game);
    if (auto* player=GameSessionManager::FindPlayer(game,id)) {
        // The PC callback resets a copy, so the accumulated level survives.
        auto copy=CopyLevels();
        ui::MapSlot<8>(copy,player->mUnknown28)=0;
        ShowSpeaker(*player);
    }
}

void SkirmishMenu::UpdateStatus(float elapsed) {
    if (!multiplayer || !Current()) return;
    voiceElapsed+=elapsed;
    pingElapsed+=elapsed;
    if (host.controller || !Current()) return;
    GSMGameData game;
    host.session->ReadGame(game);
    if (pingElapsed>1) {
        auto local=host.session->LocalPlayer().mUnknown10;
        for (const auto& pair:game.mPlayers) {
            const auto& player=pair.second;
            auto key=gpg::STR_Printf("p%d_ping",player.mUnknown28+1);
            auto* label=menu?menu->Find(key.c_str()):nullptr;
            float value=host.ping?host.ping(player.mUnknown10):0;
            if (!label) continue;
            auto& style=label->style;
            if (value>0) {
                style.text=gpg::STR_Printf("%0.0f",double(value));
                style.color=value>=500?0xffff0000:value>=400?0xffffff00:0xffffffff;
            } else if (value==0 && player.mUnknown2A && local!=player.mUnknown10) {
                style.text="!";
                style.color=0xffff0000;
            } else style.text="-";
        }
        pingElapsed=0;
    }
    if (voiceElapsed>.5f) {
        for (const auto& pair:game.mPlayers) {
            const auto& player=pair.second;
            auto& level=ui::MapSlot<8>(levels,player.mUnknown28);
            if (level>2) {
                level=0;
                Microphone(player,false);
            } else level+=voiceElapsed;
        }
        voiceElapsed=0;
    }
}
} // namespace Moho
