#include "GSMConnection.h"
#include "GameSessionManager.h"
#include "GSMPlayerMessage.h"
#include "Message.h"

namespace Moho {
bool GSMConnection::Acknowledge() const {
    std::lock_guard lock(mMutex);
    return true;
}

void GSMConnection::CancelFinalization(const GSMPlayerData& player) {
    std::lock_guard lock(mMutex);
    if (mPhase!=1 || !mCurrent) return;
    GSMGameData game;
    if (mCurrent->ReadGame(game)) {
        game.mUnknown1B4=false;
        for (auto& entry:game.mPlayers) {
            auto& p=entry.second;
            if (p.mUnknown2A) p.mUnknown2E=false;
        }
    }
    // Clients receive the affected player first and the new roster second.
    CMessage message(0x97);
    CMessageStream stream(message);
    if (!WriteGSMPlayerData(stream,player)) return;
    Broadcast(message);
    Publish(game);
}

bool GSMConnection::RequestFinalization() const {
    std::lock_guard lock(mMutex);
    Broadcast(CMessage(0x95));
    return true;
}

float GSMConnection::PeerLatency(unsigned id) const {
    std::lock_guard lock(mMutex);
    auto* peer=Peer(id);
    return peer?peer->Latency():0.f;
}
} // namespace Moho
