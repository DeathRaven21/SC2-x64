#include "GSMConnection.h"
#include "GSMConnectionAdapter.h"
#include "GameSessionManager.h"

namespace Moho {
GameSessionManager* GSMConnection::CreateLobbyHost(const GSMGameData& game,
                                                   const GSMPlayerData& player) {
    std::unique_lock lock(mMutex);
    if (mPhase!=0 && mPhase!=2) return nullptr;
    auto make=Adapter().hooks.createManager;
    if (!make) return nullptr;
    auto* manager=make();
    if (!manager) return nullptr;
    mCurrent=manager;
    // The factory owns the session. Map loading runs without the lobby lock.
    auto owner=manager->weak_from_this().lock();
    lock.unlock();
    manager->PrepareHost(game,player);
    lock.lock();
    // The original advances to hosting even if the new connector expired.
    OpenSteamConnector(game);
    mPhase=1;
    return mCurrent;
}

void GSMConnection::ReleaseLobbyHost(const std::function<void(GameSessionManager*)>& release) {
    std::lock_guard lock(mMutex);
    if (mPhase!=1) return;
    auto* manager=mCurrent;
    // Destruction can call Detach and reset the link here. A manager can
    // also outlive the lobby when another native owner still references it.
    if (manager && release) release(manager);
    if (mCurrent==manager) mCurrent=nullptr;
}
} // namespace Moho
