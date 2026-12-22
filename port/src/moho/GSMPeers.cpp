#include "GSMConnection.h"
#include "GameSessionManager.h"
#include "GSMGameMessage.h"
#include "GSMPlayerMessage.h"
#include "Message.h"
#include <cstring>

namespace Moho {
void GSMConnection::SetPeer(unsigned id,INetConnection* peer) {
    std::lock_guard lock(mMutex);
    if (peer) mPeers[id]=peer;
    else mPeers.erase(id);
}
INetConnection* GSMConnection::Peer(unsigned id) const {
    std::lock_guard lock(mMutex);
    auto it=mPeers.find(id);
    return it==mPeers.end()?nullptr:it->second;
}
GSMConnection::Peers GSMConnection::PeerSnapshot() const {
    std::lock_guard lock(mMutex);
    return mPeers;
}
bool GSMConnection::SendTo(unsigned id,const CMessage& message) const {
    std::lock_guard lock(mMutex);
    if (auto* peer=Peer(id)) {
        peer->Send(message);
        return true;
    }
    auto lobby=mLobby;
    if (!lobby) return false;
    auto it=lobby->recipients.find(id);
    if (it==lobby->recipients.end() || !it->second) return false;
    it->second(message);
    return true;
}
void GSMConnection::Broadcast(const CMessage& message) const {
    std::lock_guard lock(mMutex);
    std::set<unsigned> ids;
    for (const auto& entry:mPeers) ids.insert(entry.first);
    if (mLobby) for (const auto& entry:mLobby->recipients) ids.insert(entry.first);
    for (auto id:ids) SendTo(id,message);
}

bool GSMConnection::Remove(const GSMPlayerData& player,unsigned reason) {
    std::lock_guard lock(mMutex);
    const auto id=player.mUnknown10;
    auto lobby=mLobby;
    auto* peer=Peer(id);
    if (peer || (lobby && lobby->recipients.count(id))) {
        if (lobby && lobby->removeProvider) lobby->removeProvider(player);
        if (lobby && lobby->removeVoice) lobby->removeVoice(id);
        mPeers.erase(id);
        if (mLobby && mLobby->recipients.count(id)) {
            auto rest=std::make_shared<Lobby>(*mLobby);
            rest->recipients.erase(id);
            mLobby=std::move(rest);
        }
        // The low byte selects the directed message. Its payload still
        // carries the complete reason word after the player record.
        CMessage removal(static_cast<unsigned char>(reason));
        CMessageStream body(removal);
        WriteGSMPlayerData(body,player);
        body.WriteBlock(reinterpret_cast<const char*>(&reason),sizeof reason);
        if (peer) {
            peer->Send(removal);
            peer->Disconnect();
        } else if (const auto& send=lobby->recipients.at(id)) send(removal);
    }
    CMessage notice(0x88,sizeof id);
    std::memcpy(notice.Payload(),&id,sizeof id);
    Broadcast(notice);
    if (mCurrent) mCurrent->HandleRemoval(player,reason);
    return true;
}

bool GSMConnection::Publish(const GSMGameData& game) {
    std::unique_lock lock(mMutex);
    CMessage update(0x8c);
    CMessageStream stream(update);
    if (!WriteGSMGameData(stream,game,mLobby?mLobby->mode:0)) return false;
    Broadcast(update);
    if (auto* manager=mCurrent) {
        lock.unlock();
        manager->UpdateGame(game);
        lock.lock();
    }
    auto lobby=mLobby;
    if (lobby && lobby->mode==3 && lobby->publishProvider) lobby->publishProvider(game);
    return true;
}

bool GSMConnection::SendGame(const GSMGameData& game,unsigned source) {
    std::lock_guard lock(mMutex);
    auto lobby=mLobby;
    if (!lobby) return false;
    CMessage request(0x93);
    CMessageStream stream(request);
    return WriteGSMGameData(stream,game,lobby->mode)
        && stream.WriteBlock(reinterpret_cast<const char*>(&source),sizeof source)
        && SendTo(lobby->hostId,request);
}
} // namespace Moho
