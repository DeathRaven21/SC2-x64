#include "SCGameSessionManager.h"
#include "SCGameSessionServices.h"
#include "MatchmakingInbox.h"
#include "SimDriver.h"
#include "UIDialog.h"
#include "UserFrame.h"
#include "UserPrefs.h"
#include "gpg/Time.h"

namespace Moho {
std::string SCGameSessionManager::Label(const char* table,const char* key) const {
    auto services=mHost.services;
    return services && services->localize?services->localize(table,key):key;
}

void SCGameSessionManager::DisconnectDetected() {
    auto services=mHost.services;
    if (mDisconnectShown || (services && services->summaryVisible) ||
        (mGame.mUnknown1A5 && mGame.mUnknown1B6)) return;
    if (mDisconnectDismissed) {
        auto now=mHost.ticks?mHost.ticks():gpg::time::GetTicks();
        auto elapsed=std::int64_t(std::uint64_t(now)-std::uint64_t(mLastTicks));
        if (!(gpg::time::TicksToMilliseconds(elapsed)>10000.)) return;
    }
    mDisconnectDismissed=false;
    mDisconnectShown=true;
    auto ok=Label(nullptr,"dialog_ok");
    auto text=Label("multiplayer_general","multiplayer_NetworkProblemOthers");
    if (mHost.dialog) {
        DialogRequest request;
        request.text=text.c_str();
        request.labels[0]=ok.c_str();
        request.pause=true;
        mHost.dialog(request);
    }
}

void SCGameSessionManager::DisconnectCleared() {
    if (mDisconnectShown && mHost.toggleDialog) mHost.toggleDialog(false);
    mDisconnectDismissed=false;
    mDisconnectShown=false;
}

void SCGameSessionManager::DisconnectDismissed() {
    mDisconnectShown=false;
    mDisconnectDismissed=true;
    mLastTicks=mHost.ticks?mHost.ticks():gpg::time::GetTicks();
}

void SCGameSessionManager::DisconnectQuit() {
    mDisconnectShown=false;
    mDisconnectDismissed=false;
    QuitDriver();
    if (!mGame.mUnknown1A5) ShowSummary();
}

void SCGameSessionManager::QuitDriver() {
    auto services=mHost.services;
    if (!services) return;
    if (auto* driver=services->driver) {
        auto* world=services->world;
        if (world && world->Player().Army(world->FocusArmy())) {
            driver->StopRecording();
            driver->QuitGame();
        } else driver->EjectOthers();
    }
}

void SCGameSessionManager::DefaultHook6C() {
    CancelCountdown();
    auto services=mHost.services;
    if (services && services->inbox) services->inbox->Publish(GSMGameData{},0,{});
}

void SCGameSessionManager::SyncPlayerStats(bool repeat,const GSMScoreServices& scores) {
    std::lock_guard lock(mMutex);
    if (mReported && !repeat) return;
    auto services=mHost.services;
    if (services && services->shutdownVoice) services->shutdownVoice();
    GameSessionManager::SyncPlayerStats(repeat,scores);
    if (mHost.preferences && mHost.preferences->HasFile()) mHost.preferences->Save();
    if (mHost.preferences && !mHost.preferences->Corrupted() && services && services->afterSave)
        services->afterSave();
}
} // namespace Moho
