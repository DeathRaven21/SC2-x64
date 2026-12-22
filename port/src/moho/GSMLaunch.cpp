#include "GSMConnection.h"
#include "GameSessionManager.h"
#include "Message.h"
#include "gpg/Log.h"
#include <utility>

namespace Moho {
void GSMConnection::SetLobby(std::shared_ptr<const Lobby> lobby) {
    std::lock_guard lock(mMutex);
    mLobby=std::move(lobby);
}

unsigned GSMConnection::Phase() const {
    std::lock_guard lock(mMutex);
    return mPhase;
}

bool GSMConnection::CheckConnections(std::string& reason) const {
    std::lock_guard lock(mMutex);
    GSMGameData game;
    if (!mCurrent || !mCurrent->ReadGame(game)) {
        reason+="No game to launch\n";
        return false;
    }
    bool connected=true;
    for (const auto& item:game.mPlayers) {
        const auto& from=item.second;
        if (from.mUnknown10==game.mUnknown40 || !from.mUnknown2A) continue;
        // Collect every missing row and every missing peer before returning.
        const auto* peers=[&]() -> const std::set<unsigned>* {
            if (!mLobby) return nullptr;
            auto it=mLobby->connections.find(from.mUnknown10);
            return it==mLobby->connections.end()?nullptr:&it->second;
        }();
        if (!peers) {
            reason+="No connection data for "+from.mUnknown40+"\n";
            connected=false;
            continue;
        }
        for (const auto& other:game.mPlayers) {
            const auto& to=other.second;
            if (from.mUnknown10==to.mUnknown10 || !to.mUnknown2A) continue;
            if (!peers->count(to.mUnknown10)) {
                reason+=from.mUnknown40+" has no connection to "+to.mUnknown40;
                connected=false;
            }
        }
    }
    return connected;
}

bool GSMConnection::CheckPlayers(std::string& reason,bool finalized) const {
    std::lock_guard lock(mMutex);
    GSMGameData game;
    if (!mCurrent || !mCurrent->ReadGame(game)) {
        reason+="No game to launch\n";
        return false;
    }
    bool result=true;
    for (const auto& item:game.mPlayers) {
        const auto& p=item.second;
        if (p.mUnknown10==game.mUnknown40 || !p.mUnknown2A) continue;
        if (finalized?p.mUnknown2E:(p.mUnknown2D || p.mUnknown2B)) continue;
        reason+=p.mUnknown40+(finalized?" is not finalized\n":" is not ready\n");
        result=false;
    }
    return result;
}
bool GSMConnection::CheckReady(std::string& reason) const {
    return CheckPlayers(reason,false);
}
bool GSMConnection::CheckFinalized(std::string& reason) const {
    return CheckPlayers(reason,true);
}

bool GSMConnection::CanLaunch(std::string& reason) const {
    std::lock_guard lock(mMutex);
    GSMGameData game;
    if (!mCurrent || !mCurrent->ReadGame(game)) {
        reason+="No game to launch\n";
        return false;
    }
    return CheckConnections(reason) && CheckReady(reason);
}

bool GSMConnection::AnnounceLaunch() {
    std::lock_guard lock(mMutex);
    auto lobby=mLobby;
    CMessage message(0x98);
    Broadcast(message);
    if (lobby && lobby->mode==3 && lobby->launchProvider) lobby->launchProvider();
    mPhase=4;
    return true;
}
} // namespace Moho

bool GameSessionManager::CanLaunch(std::string& reason) const {
    std::lock_guard lock(mMutex);
    auto transport=mTransport;
    reason="Cannot launch because....\n";
    if (transport && transport->connection) {
        if (transport->connection->CanLaunch(reason)) return true;
    } else reason+="No game to launch\n";
    gpg::LOG_Printf("%s",reason.c_str());
    return false;
}

bool GameSessionManager::Launch() { return Launch(false); }

bool GameSessionManager::Launch(bool force) {
    std::unique_lock lock(mMutex);
    if (!force) {
        std::string reason;
        if (!Active() || !CanLaunch(reason)) return false;
        auto link=mTransport->connection;
        lock.unlock();
        if (!link->AnnounceLaunch()) return false;
        lock.lock();
    }
    // This return reports admission to the launch path. The simulation
    // startup hook has its own result, which the caller discards.
    auto transport=mTransport;
    if (transport && transport->startMatch) transport->startMatch(*this);
    else if (transport && transport->userLua && transport->queue)
        StartMatch(transport->userLua,*transport->queue);
    return true;
}
