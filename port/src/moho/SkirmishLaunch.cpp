#include "SkirmishMenu.h"
#include "UIDialog.h"
#include "gpg/ByteString.h"

namespace Moho {
void SkirmishMenu::Warning(const std::string& message,const std::string& ok) {
    if (host.warning) return host.warning(message,ok);
    if (!host.dialog) return;
    DialogRequest request;
    request.text=message.c_str();
    request.labels[0]=ok.c_str();
    request.pause=true;
    host.dialog(request);
}

void SkirmishMenu::StartPreload() {
    auto current=std::make_shared<std::weak_ptr<CBackgroundTask>>();
    auto task=std::make_shared<CBackgroundTask>("Preload Loading Movies",
        [current,weak=std::weak_ptr<Listeners>(listeners)](CBackgroundTaskControl&) {
            if (auto state=weak.lock()) {
                std::lock_guard guard(state->lock);
                auto* menu=state->owner;
                if (menu && menu->preload && current->lock()==menu->preload)
                    return menu->PreloadMovies();
            }
            return false;
        });
    *current=task;
    {
        std::lock_guard guard(listeners->lock);
        preload=task;
    }
    if (host.startPreload) host.startPreload(task);
    else task->Start();
}

bool SkirmishMenu::RequestLaunch() {
    if (!Current() || !host.session->Active()) return false;
    GSMGameData game;
    host.session->ReadGame(game);
    auto lookup=[&](const char* table,const char* key) {
        return host.localize?host.localize(table,key):std::string(key);
    };
    auto warn=[&](const char* key) {
        auto ok=lookup(nullptr,"dialog_ok");
        Warning(lookup("skirmish_menu",key),ok);
        return false;
    };
    auto count=host.session->PlayerCount();
    if (!count) return warn("player_no_sandbox_warning");
    if (count>game.mUnknown80) return warn("player_not_enough_start_spots");
    if (!gpg::ByteString::StartsWithNoCase(game.mVictory.c_str(),"sandbox") &&
        host.session->TeamCount()<2) return warn("player_no_sandbox_warning");

    // Keep scanning after a conflict. The last translated warning wins.
    std::string warning;
    bool valid=true,ready=true;
    auto reject=[&](const char* table,const char* key) {
        warning=lookup(table,key);
        valid=false;
    };
    const bool random=gpg::ByteString::StartsWithNoCase(game.mSpawn.c_str(),"random");
    for (const auto& entry:game.mPlayers) {
        const auto& player=entry.second;
        if (player.mUnknown2B) continue;
        for (const auto& other:game.mPlayers) {
            const auto& next=other.second;
            if (next.mUnknown2B || next.mUnknown10==player.mUnknown10) continue;
            if (player.mUnknown35==next.mUnknown35 && !random)
                reject("skirmish_menu","player_same_start_pos");
            if (player.mUnknown1C==next.mUnknown1C)
                reject("skirmish_menu","player_same_color");
        }
        if (player.mUnknown2A) {
            if (game.mUnknown1B7!=player.mUnknown3C) {
                if (game.mUnknown1B7) reject("x360_warning","locked_dlc_nostart");
                else reject("skirmish_menu","dlc_client_nostart_pc");
            }
            if (!player.mUnknown2D) ready=false;
        }
    }
    if (!valid) {
        Warning(warning,lookup(nullptr,"dialog_ok"));
        return false;
    }
    if (!host.controller && !ready) return warn("player_not_ready");

    game.mUnknown14=3;
    if (!Current()) return false;
    const auto index=host.session->LocalPlayer().mUnknown10;
    if (host.submitGame) host.submitGame(game,index);
    else host.session->SubmitGame(game,index);
    StartPreload();
    if (!Current()) return false;
    return host.launchSession?host.launchSession(false):host.session->Launch(false);
}
} // namespace Moho
