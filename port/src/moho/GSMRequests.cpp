#include "GSMConnection.h"
#include "GSMDataCopy.h"
#include "GSMPlayerMessage.h"
#include "GameSessionManager.h"
#include "Message.h"

namespace Moho {
bool GSMConnection::SendRequest(const GSMPlayerData& player,const unsigned char* slot) {
    std::lock_guard lock(mMutex);
    auto lobby=mLobby;
    if (!lobby) return false;
    auto peer=lobby->recipients.find(lobby->hostId);
    if (peer==lobby->recipients.end() || !peer->second) return false;
    CMessage request(slot?0x8f:0x9a);
    CMessageStream stream(request);
    if (!WriteGSMPlayerData(stream,player)) return false;
    if (slot && !stream.WriteBlock(reinterpret_cast<const char*>(slot),1)) return false;
    peer->second(request);
    return true;
}

bool GSMConnection::SendMove(const GSMPlayerData& player,unsigned char slot) {
    return SendRequest(player,&slot);
}
bool GSMConnection::SendObserve(const GSMPlayerData& player) {
    return SendRequest(player,nullptr);
}
} // namespace Moho

void GameSessionManager::NotifyChat(const GSMPlayerData& player,unsigned channel,const char* text) const {
    std::lock_guard lock(mMutex);
    Event event{Event::Chat};
    event.player=&player;
    event.value=channel;
    if (text) event.text=text;
    Notify(event);
}

bool GameSessionManager::RequestObserve(unsigned& reason) {
    std::unique_lock lock(mMutex);
    auto player=LocalPlayer();
    Moho::gsm::RoundPlayer(player);
    if (mActive) return Observe(LocalPlayer(),reason);
    auto transport=mTransport;
    lock.unlock();
    if (transport && transport->connection) transport->connection->SendObserve(player);
    return true;
}

bool GameSessionManager::RequestMove(unsigned char slot,unsigned& reason) {
    std::unique_lock lock(mMutex);
    if (mActive) return RequestMove(LocalPlayer(),slot,reason);
    auto transport=mTransport;
    auto player=LocalPlayer();
    lock.unlock();
    if (transport && transport->connection) transport->connection->SendMove(player,slot);
    return true;
}

bool GameSessionManager::RequestMove(const GSMPlayerData& player,unsigned char slot,unsigned& reason) {
    std::lock_guard lock(mMutex);
    // The original rejects a found (slot, ID) pair at 0xad8ec7. Only a
    // missing source reaches the mask and target tests.
    if (FindPlayer(player)) {
        reason=0x40;
        return false;
    }
    if (mGame.mUnknown28==0 && (slot&31)==0) {
        reason=8;
        return true;
    }
    if (FindSlot(slot)) {
        reason=4;
        return false;
    }
    // The x86 code now passes the end iterator to the move operation.
    // There is no player record to copy or erase in that case.
    reason=0x40;
    return false;
}

bool GameSessionManager::MovePlayer(const GSMPlayerData& player,unsigned char slot) {
    std::unique_lock lock(mMutex);
    auto range=mGame.mPlayers.equal_range(player.mUnknown28);
    for (auto it=range.first;it!=range.second;++it) {
        if (it->second.mUnknown10!=player.mUnknown10) continue;
        auto value=it->second;
        mGame.mPlayers.erase(it);
        value.mUnknown28=slot;
        auto changed=mGame.mPlayers.emplace(slot,value);
        Moho::gsm::RoundPlayer(changed->second);
        lock.unlock();
        Publish();
        return true;
    }
    return false;
}
