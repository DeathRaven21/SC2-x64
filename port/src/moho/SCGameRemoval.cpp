#include "SCGameSessionManager.h"
#include "SCGameSessionServices.h"
#include "GSMConnection.h"
#include "Localization.h"
#include "UIDialog.h"
#include "UISceneChat.h"
#include "gpg/Log.h"
#include "gpg/Str.h"

namespace Moho {
void SCGameSessionManager::DisconnectNotice(const std::string& name) const {
    auto format=LOC(mHost.lua,"<LOC Engine0002>%s disconnected.");
    auto text=gpg::STR_Printf(format.c_str(),name.c_str());
    auto services=mHost.services;
    if (services && services->notice) services->notice(text);
}

std::string SCGameSessionManager::DisconnectText() const {
    return ui::DisconnectSuffix(Label("host_game","player_disconnected"));
}

void SCGameSessionManager::SummaryDisconnect(const std::string& name) const {
    AppendSummary(ui::ChatDeparture(name,DisconnectText()));
}

void SCGameSessionManager::PendingPlayer(unsigned id) {
    std::lock_guard lock(mMutex);
    if (!mGame.mUnknownD1) {
        gpg::LOG_Printf("This game says it is single player, but we just lost a client connection. This is a bug");
        return;
    }
    auto services=mHost.services;
    const auto* p=FindPlayer(id);
    bool human=p && !p->mUnknown2B && p->mUnknown2A;
    if (mState==2) {
        if (human) {
            if (services) services->disconnectedPlayer=id;
            DisconnectNotice(p->mUnknown40.c_str());
        }
        mGame.mUnknown1B6=true;
    } else if (mGame.mUnknown1B4) {
        auto link=mTransport?mTransport->connection:nullptr;
        if (Active() && human && link) link->CancelFinalization(*p);
        CancelCountdown();
    }
    if (services && services->summaryVisible) {
        // Finalization may have replaced the entire roster.
        if (auto* current=FindPlayer(id)) SummaryDisconnect(current->mUnknown40.c_str());
    }
}

bool SCGameSessionManager::HandleRemoval(const GSMPlayerData& player,unsigned& reason) {
    std::lock_guard lock(mMutex);
    // A caller can pass the very record the base manager erases.
    auto copy=player;
    GameSessionManager::HandleRemoval(copy,reason);
    if (mGame.mUnknown1B4) {
        auto link=mTransport?mTransport->connection:nullptr;
        if (Active() && link) link->CancelFinalization(copy);
        CancelCountdown();
        if (copy.mUnknown2A) {
            auto text=gpg::STR_Printf("%s%s",copy.mUnknown40.empty()?"(null)":copy.mUnknown40.c_str(),
                                      DisconnectText().c_str());
            auto ok=Label(nullptr,"dialog_ok");
            if (mHost.dialog) {
                DialogRequest request;
                request.text=text.c_str();
                request.labels[0]=ok.c_str();
                request.pause=true;
                mHost.dialog(request);
            }
        }
    }
    // The PC wrapper preserves the reason bits but always reports success.
    return true;
}
} // namespace Moho
