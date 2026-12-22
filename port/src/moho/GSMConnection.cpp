#include "GSMConnection.h"
#include "GameSessionManager.h"
#include <utility>

namespace Moho {
bool GSMConnection::Attach(GameSessionManager* manager) {
    std::lock_guard lock(mMutex);
    if (mCurrent) return false;
    mCurrent=manager;
    return true;
}
bool GSMConnection::HasSession() const {
    std::lock_guard lock(mMutex);
    return mCurrent!=nullptr;
}
bool GSMConnection::IsCurrent(const GameSessionManager* manager) const {
    std::lock_guard lock(mMutex);
    return manager && manager==mCurrent;
}
bool GSMConnection::Detach(GameSessionManager* manager) {
    std::lock_guard lock(mMutex);
    if (manager!=mCurrent) return false;
    if (close) close(false);
    mCurrent=nullptr;
    if (reset) reset();
    return true;
}
} // namespace Moho

GameSessionManager::~GameSessionManager() {
    if (mTransport && mTransport->connection) mTransport->connection->Detach(this);
}

void GameSessionManager::SetTransport(std::shared_ptr<const Transport> transport) {
    std::unique_lock lock(mMutex);
    auto old=std::move(mTransport);
    mTransport=std::move(transport);
    if (old && old->connection && (!mTransport || old->connection!=mTransport->connection)) {
        lock.unlock();
        old->connection->Detach(this);
    }
}

void GameSessionManager::MarkClosed() {
    std::lock_guard lock(mMutex);
    mState=3;
    mGame.mUnknown1B5=true;
}
bool GameSessionManager::MarkClosedOnce() {
    std::lock_guard lock(mMutex);
    if (!mClosedOnce) {
        mClosedOnce=true;
        MarkClosed();
    }
    return true;
}
bool GameSessionManager::Disconnect() {
    std::lock_guard lock(mMutex);
    MarkClosed();
    auto transport=mTransport;
    if (transport && transport->connection) transport->connection->Detach(this);
    mGame.mPlayers.clear();
    return true;
}
bool GameSessionManager::IsParticipant() const {
    std::lock_guard lock(mMutex);
    return !mUnknown29B && !LocalPlayer().mUnknown2B;
}
