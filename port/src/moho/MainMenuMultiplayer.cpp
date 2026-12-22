#include "MainMenu.h"
#include "GameSessionManager.h"
#include "GameTime.h"
#include "MauiEvent.h"
#include "ScenarioPath.h"
#include "SkirmishSetup.h"

namespace Moho {
void MainMenu::RefreshUser() {
    if (!menu) return;
    auto* group=menu->Find("g_steam_username");
    if (!group) return;
    const bool available=host.hasAvatar && host.hasAvatar();
    group->SetVisible(available);
    if (!available) return;
    if (auto* avatar=menu->Find("avatar"))
        if (host.applyAvatar) host.applyAvatar(*avatar);
    if (auto* label=menu->Find("label_gamertag"))
        label->style.text=host.displayName?host.displayName():"";
}

void MainMenu::CloseDialog() {
    if (host.dialogVisible && host.dialogVisible() && host.closeDialog) host.closeDialog();
}

void MainMenu::Connecting(bool quick) {
    MainMenuDialog dialog;
    dialog.accept=Localized(nullptr,"dialog_cancel");
    dialog.message=Localized("join_game","connecting");
    dialog.confirm=[this,quick] {
        CloseDialog();
        if (quick) {                                                           // 0xc59810
            if (host.cancelQuickMatch) host.cancelQuickMatch();
        } else if (host.requestExit) host.requestExit(6,false);                // 0xc597e0
    };
    if (host.dialog) host.dialog(dialog);
}

void MainMenu::JoinStarted() {
    if (host.dlcEnabled && *host.dlcEnabled && host.activateMods) host.activateMods();
    Connecting(false);
}

void MainMenu::JoinError(unsigned error) {
    MainMenuDialog dialog;
    dialog.accept=Localized(nullptr,"dialog_ok");
    switch (error) {
    case 0x200:dialog.message=Localized("join_game","game_join_full");break;
    case 0x2000:dialog.message=Localized("join_game","join_mod_mismatch");break;
    case 0x4000:dialog.message=Localized("skirmish_menu","dlc_client_nojoin_pc");break;
    default:dialog.message=Localized("join_game","join_general_fail");break;
    }
    if (host.dialog) host.dialog(dialog);
}

void MainMenu::JoinResult(bool success,unsigned error,GameSessionManager* session) {
    CloseDialog();
    if (!success) {
        JoinError(error);
        return;
    }
    std::lock_guard lock(joinMutex);
    pendingSession=session;
    pending=Pending::Joined;
}

bool MainMenu::QuickMatchResult(GameSessionManager* session,int status) {
    if (status>=0 && status<=3) return true;
    std::lock_guard lock(joinMutex);
    pendingSession=session;
    pending=status==4?Pending::Joined:Pending::Failed;
    return true;
}

void MainMenu::CompleteJoin(GameSessionManager* session) {
    CloseDialog();
    if (!session) return;
    auto* current=host.session?*host.session:nullptr;
    if (current && (!host.currentSession || host.currentSession(current))) return;
    if (host.session) *host.session=session;
    if (host.skirmishRefreshMap) *host.skirmishRefreshMap=true;
    if (host.skirmishRefreshSlots) *host.skirmishRefreshSlots=true;
    Activate(false);
    if (host.skirmish) host.skirmish(2,!session->Active());
}

void MainMenu::Update() {
    if (host.controller && host.primaryCaptured && !host.primaryCaptured() && host.capturePrimary)
        host.capturePrimary();
    std::lock_guard lock(joinMutex);
    if (pending==Pending::None) return;
    if (pending==Pending::Joined) CompleteJoin(pendingSession);
    else {
        CloseDialog();
        JoinError(0);
    }
    pendingSession=nullptr;
    pending=Pending::None;
}

void MainMenu::RequestQuickMatch() {
    if (!host.catalogReady) return;
    if (host.loadSetup) host.loadSetup(true,host.dlcEnabled && *host.dlcEnabled);
    if (!host.catalog) return;
    auto* selected=host.catalog->LastScenario(host.lastScenario?host.lastScenario():"");
    if (!selected) return;
    GSMGameData game;
    game.mUnknownD0=true;
    game.mUnknown84="Quick Match";
    game.mUnknown44=1000;
    game.mUnknownDC=false;
    game.mUnknown40=0;
    game.mUnknown24=8;
    game.mUnknownD1=true;
    game.mUnknownBC=host.ticks?host.ticks():unsigned(GameTicks());
    game.mUnknown48=selected->id.c_str();
    // The x86 call passes two by-value string objects through a variadic
    // formatter. Keep the scenario template and pass native character data.
    game.mUnknown64=ScenarioPath(game.mUnknown48);
    game.mUnknownD4=-1;
    game.mUnknownDD=false;
    game.mUnknown1A0=4;
    if (host.setMode) host.setMode(3);
    if (host.quickMatch) host.quickMatch(game);
    Connecting(true);
}

bool MainMenu::Multiplayer(MainMenuAction action,const MauiEvent& event) {
    using Action=MainMenuAction;
    const bool select=host.controller?event.button==EMJB_A:host.allowMultiplayer;
    switch (action) {
    case Action::Avatar:                                                       // 0xc59e90
        if (host.catalogReady && host.overlay) host.overlay("community");
        break;
    case Action::Chat:if (host.chat) host.chat();break;                        // 0xc59f80
    case Action::Leaderboards:if (host.leaderboards) host.leaderboards();break; // 0xc59f10
    case Action::Ranked:                                                       // 0xc59ff0
        if (select) {
            Activate(false);
            if (host.ranked) host.ranked(true);
        }
        break;
    case Action::QuickMatch:if (select) RequestQuickMatch();break;
    case Action::PublicGame:case Action::PrivateGame:case Action::LanGame: {     // 0xc5a480,0xc5a520,0xc5a660
        const bool lan=action==Action::LanGame;
        if (lan || host.catalogReady) {
            Activate(false);
            if (host.setMode) host.setMode(lan?1:3);
            if (host.browseGames) host.browseGames(lan?1:2,true);
        }
        break;
    }
    case Action::Host:                                                         // 0xc5a5c0
        if (host.catalogReady) {
            if (host.dlcEnabled && *host.dlcEnabled && host.activateMods) host.activateMods();
            Activate(false);
            if (host.hostGame) host.hostGame(true);
        }
        break;
    default:return false;
    }
    return true;
}
} // namespace Moho
