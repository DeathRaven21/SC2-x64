#include "SCGameSessionManager.h"
#include "SCGameSessionServices.h"
#include "GSMConnection.h"
#include "SessionExit.h"
#include "SimDriver.h"
#include "UIDialog.h"
#include "UserFrame.h"
#include "gpg/Str.h"

namespace Moho {
void SCGameSessionManager::RequestExit() {
    auto services=mHost.services;
    if (services && services->sessionExit) services->sessionExit->Request(7,false);
}

void SCGameSessionManager::ShowSummary() {
    ShowSessionSummary(mHost,[weak=weak_from_this()] {
        if (auto manager=weak.lock()) static_cast<SCGameSessionManager&>(*manager).RequestExit();
    });
}

void ShowSessionSummary(const SCGameSessionHost& host,std::function<void()> onClose) {
    auto services=host.services;
    if (services && services->showSummary) return services->showSummary();
    if (services && services->world && !services->world->ArmyScores().empty()) {
        if (services->summaryVisible) return;
        if (services->initializeSummary) services->initializeSummary();
        if (services->populateSummary) services->populateSummary();
        if (services->toggleSummary) services->toggleSummary(true);
        return;
    }
    auto label=[&](const char* table,const char* key) {
        return services && services->localize?services->localize(table,key):std::string(key);
    };
    auto ok=label(nullptr,"dialog_ok");
    auto text=label("multiplayer_over","you_have_won");
    if (host.dialog) {
        DialogRequest request;
        request.text=text.c_str();
        request.labels[0]=ok.c_str();
        request.callbacks[0]=std::move(onClose);
        request.pause=true;
        host.dialog(request);
    }
}

void SCGameSessionManager::DesyncQuit() {
    auto link=mTransport?mTransport->connection:nullptr;
    if (!link || !link->IsCurrent(this) || IsCampaign()) {
        RequestExit();
        return;
    }
    QuitDriver();
    ShowSummary();
}

void SCGameSessionManager::Desync(int,std::vector<std::string> names) {
    std::string players;
    for (auto& name:names) players+=gpg::STR_Printf("%s ",name.c_str());
    auto title=Label("desync_menu","desync_menu_DesyncMsg");
    auto text=gpg::STR_Printf("%s:\n%s",title.c_str(),players.c_str());
    DialogRequest request;
    request.text=text.c_str();
    if (mGame.mUnknown1A5) {
        mGame.mUnknown1B6=true;
        if (mHost.dialog) mHost.dialog(request);
        DisconnectQuit();
    } else {
        auto resume=Label("desync_menu","desync_menu_DesyncResume");
        auto quit=Label("desync_menu","desync_menu_DesyncQuit");
        request.labels[0]=quit.c_str();
        request.labels[1]=resume.c_str();
        request.callbacks[0]=[weak=weak_from_this()] {
            if (auto manager=weak.lock()) static_cast<SCGameSessionManager&>(*manager).DesyncQuit();
        };
        request.pause=true;
        if (mHost.dialog) mHost.dialog(request);
    }
    auto services=mHost.services;
    if (services && services->syncLog && services->driver) services->driver->EjectOthers();
}
} // namespace Moho
