#include "GSMConnection.h"
#include "GSMConnectionAdapter.h"
#include "GameSessionManager.h"
#include "NetConnector.h"
#include "SessionExit.h"
#include "gpg/Log.h"
#include <chrono>
#include <thread>

namespace Moho {
void GSMConnection::CloseConnector(std::unique_lock<std::recursive_mutex>& lock) {
    gpg::LOG_Printf("CloseConnector");
    const auto closing=mConnector;
    if (closing.expired()) return;
    if (auto connector=closing.lock()) {
        connector->Release();
        connector->Poll();
    }

    // The last connector reference may be owned by another thread which
    // needs the lobby lock to finish. Keep only a weak reference while waiting.
    auto delay=mLobby?mLobby->waitMilliseconds:std::function<void(unsigned)>{};
    lock.unlock();
    while (!closing.expired()) {
        if (delay) delay(25);
        else std::this_thread::sleep_for(std::chrono::milliseconds(25));
    }
    lock.lock();
    // A concurrent host request may have installed a replacement meanwhile.
    if (!closing.owner_before(mConnector) && !mConnector.owner_before(closing))
        mConnector.reset();
    gpg::LOG_Printf("Done closing connector");
}

void GSMConnection::Close(bool immediate) {
    std::unique_lock lock(mMutex);
    if (immediate) {
        if (mAdapter) mAdapter->mCloseQueued=false;
        CloseConnector(lock);
    } else {
        gpg::LOG_Printf("QueueCloseConnector");
        Adapter().mCloseQueued=true;
    }
    auto lobby=mLobby;
    if (lobby && lobby->closeSteam) lobby->closeSteam();
    lobby=mLobby;
    if (lobby && lobby->closeLAN) lobby->closeLAN();
    if (close) close(immediate);
}

void GSMConnection::ProcessQueuedClose() {
    std::unique_lock lock(mMutex);
    if (!mAdapter || !mAdapter->mCloseQueued) return;
    mAdapter->mCloseQueued=false;
    CloseConnector(lock);
}

void GSMConnection::Reset() {
    std::lock_guard lock(mMutex);
    mProviderLost=false;
    mPendingPlayer=~0u;
    mCurrent=nullptr;
    mPeers.clear();
    if (mAdapter) mAdapter->Reset();
    mPhase=0;
    if (reset) reset();
}

void SessionExit::Bind(const std::shared_ptr<GSMConnection>& link) {
    std::lock_guard lock(mDispatch);
    std::weak_ptr<GSMConnection> weak=link;
    disconnect=[weak] {
        if (auto c=weak.lock()) {
            std::lock_guard lock(c->mMutex);
            if (auto* s=c->mCurrent) s->Disconnect();
        }
    };
    close=[weak](bool immediate) { if (auto c=weak.lock()) c->Close(immediate); };
    reset=[weak] { if (auto c=weak.lock()) c->Reset(); };
}
} // namespace Moho
