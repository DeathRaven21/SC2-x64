#include "FrontendSession.h"
#include "GSMConnection.h"
#include "GameSessionManager.h"
#include <utility>

namespace Moho {
namespace {
using Manager=GameSessionManager;
Manager::Listener HostCallback(std::weak_ptr<FrontendSession> session) {
    return [session](const Manager::Event& event) {
        if (auto target=session.lock()) target->HostResult(event.success);
        return true;
    };
}
} // namespace

GameSessionManager* FrontendSession::Current() const {
    return connection && connection->IsCurrent(selected)?selected:nullptr;
}

void FrontendSession::Set(std::shared_ptr<GameSessionManager> manager) {
    selected=manager.get();
    owner=std::move(manager);
}

void FrontendSession::Close() {
    // Manager destruction detaches the lobby before the menu slot is cleared.
    owner.reset();
    selected=nullptr;
}

bool FrontendSession::Reset() {
    if (!Current()) return false;
    Close();
    return true;
}

void FrontendSession::ListenForHost() {
    if (selected) selected->AddListener(Manager::Event::HostResult,HostCallback(weak_from_this()));
}

void FrontendSession::HostResult(bool success) {
    std::lock_guard lock(sessionMutex);
    if (auto* manager=Current())
        manager->CheckListener(Manager::Event::HostResult,HostCallback(weak_from_this()));
    sessionResult=success?3:2;
}
} // namespace Moho
