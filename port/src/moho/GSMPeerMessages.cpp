#include "GSMConnectionAdapter.h"
#include "GSMConnection.h"
#include "GSMMessageFields.h"
#include "GSMPlayerMessage.h"
#include "GameSessionManager.h"
#include "gpg/Log.h"
#include "../gpg/FloatMath.h"

namespace Moho {
const GSMPlayerData& GSMConnectionAdapter::LocalPlayer() const {
    if (mLink.mCurrent) return mLink.mCurrent->LocalPlayer();
    gpg::LOG_Printf("No GSM. Using Dummy Player Data in ConnectionAdapter::GetLocalPlayerData");
    return mDummy;
}

GSMPlayerData GSMConnectionAdapter::CopyLocalPlayer() const {
    std::lock_guard lock(mLink.mMutex);
    return LocalPlayer();
}

void GSMConnectionAdapter::WithManager(const std::function<void(GameSessionManager*)>& visit) const {
    if (!visit) return;
    std::unique_lock lock(mLink.mMutex);
    auto* manager=mLink.mCurrent;
    // A shared session can be detached while the callback runs. Borrowed
    // sessions stay under the same recursive guard as local player reads.
    std::shared_ptr<GameSessionManager> owner;
    if (manager) {
        auto weak=manager->weak_from_this();
        owner=weak.lock();
        if (!owner && (weak.owner_before(owner) || owner.owner_before(weak))) manager=nullptr;
    }
    if (owner || !manager) lock.unlock();
    visit(manager);
}

bool GSMConnectionAdapter::Introduce(INetConnection& peer,bool response) {
    std::lock_guard lock(mLink.mMutex);
    CMessage message(response?0x87:0x86);
    CMessageStream stream(message);
    if (!WriteGSMPlayerData(stream,LocalPlayer())) return false;
    peer.Send(message);
    return true;
}

bool GSMConnectionAdapter::SendFailure(unsigned id) {
    std::lock_guard lock(mLink.mMutex);
    const auto lobby=mLink.mLobby;
    const unsigned host=lobby?lobby->hostId:0;
    if (!mLink.Peer(host) && (!lobby || !lobby->recipients.count(host))) return false;
    CMessage message(0x99);
    CMessageStream out(message);
    gsm_message::Writer write{out};
    return write(LocalPlayer().mUnknown10) && write(id) && mLink.SendTo(host,message);
}

// Called under the link lock. Host callbacks may mirror existing peers.
std::set<unsigned> GSMConnectionAdapter::RecipientIds() const {
    std::set<unsigned> ids;
    for (const auto& entry:mLink.mPeers) ids.insert(entry.first);
    if (mLink.mLobby) for (const auto& entry:mLink.mLobby->recipients) ids.insert(entry.first);
    return ids;
}

bool GSMConnectionAdapter::SendConnections() {
    std::lock_guard lock(mLink.mMutex);
    const auto lobby=mLink.mLobby;
    const unsigned host=lobby?lobby->hostId:0;
    auto ids=RecipientIds();
    if (!ids.count(host)) return false;
    CMessage message(0x89);
    CMessageStream out(message);
    gsm_message::Writer write{out};
    if (!write(LocalPlayer().mUnknown10) || !write(std::uint8_t(ids.size()))) return false;
    for (auto id:ids) if (!write(id)) return false;
    return mLink.SendTo(host,message);
}

std::set<unsigned> GSMConnectionAdapter::Connections(unsigned id) const {
    std::lock_guard lock(mLink.mMutex);
    if (!mLink.mLobby) return {};
    const auto& rows=mLink.mLobby->connections;
    auto it=rows.find(id);
    return it==rows.end()?std::set<unsigned>{}:it->second;
}

void GSMConnectionAdapter::BroadcastNetworkTest() {
    std::lock_guard lock(mLink.mMutex);
    const auto ids=RecipientIds();
    if (ids.empty()) return;
    const auto n=unsigned(ids.size());
    // Both products wrap independently before their unsigned x87 conversion.
    constexpr float duration=5.0f;
    const float rate=float((double((n+1)*n)+double(4*n))*10.0);
    CMessage message(0x9c);
    CMessageStream stream(message);
    gsm_message::Writer write{stream};
    if (!write(duration) || !write(rate)) return;
    for (auto id:ids) mLink.SendTo(id,message);
    BeginNetworkTest(duration,rate);
}

void GSMConnectionAdapter::BeginNetworkTest(float duration,float messagesPerSecond) {
    std::lock_guard lock(mLink.mMutex);
    gpg::LOG_Printf("Beginning network test. MPS: %f   Duration: %f",messagesPerSecond,duration);
    mTest.duration=duration;
    // FISTP truncates to 64 bits. Only the low word of that result survives.
    mTest.messagesPerSecond=messagesPerSecond>=-0x1p63f && messagesPerSecond<0x1p63f
        ?unsigned(static_cast<long long>(messagesPerSecond)):0;
}

GSMConnectionAdapter::NetworkTest GSMConnectionAdapter::TestSettings() const {
    std::lock_guard lock(mLink.mMutex);
    return mTest;
}

bool GSMConnectionAdapter::PeerMessage(const CMessage& message,INetConnection* from) {
    std::lock_guard lock(mLink.mMutex);
    CMessageStream stream(message);
    gsm_message::Reader read{stream};
    if (message.Type()==0x9c) {                                              // 0xae98d0
        float duration,rate;
        if (!read(duration) || !read(rate)) return false;
        // The receiving path converts through a byte before the shared setter.
        const int converted=rate>=-0x1p31f && rate<0x1p31f ? int(rate):0;
        BeginNetworkTest(gpg::LoadX87(duration),float(std::uint8_t(converted)));
        return true;
    }
    if (message.Type()==0x99) {                                              // 0xae76d0
        GSMGameData game;
        if (!mLink.mCurrent || !mLink.mCurrent->ReadGame(game)) {
            gpg::LOG_Printf("Unable to process OnFailedCOnnectPeer because we do not have a GSM");
            return true;
        }
        unsigned first,second;
        if (!read(first)) return false;
        auto sender=GameSessionManager::FindPlayer(game,first);
        if (!sender) {
            gpg::LOG_Printf("Unable to find the GSMPlayerData associated with %s, who just sent an OnFailedConnectPeer. Ignoring.",
                            from?from->AddressString().c_str():"");
            return true;
        }
        if (!read(second)) return false;
        auto recipient=GameSessionManager::FindPlayer(game,second);
        if (!recipient) {
            gpg::LOG_Printf("Unable to find the GSMPlayerData associated with uid: %d, who was the object of an OnFailedConnectPeer. Ignoring.",int(second));
            return true;
        }
        mLink.Remove(sender->mUnknown10>=recipient->mUnknown10?*sender:*recipient,0x1000);
        return true;
    }
    unsigned id;
    if (!read(id)) return false;
    if (message.Type()==0x89) {                                              // 0xae94a0
        std::uint8_t count;
        if (!read(count)) return false;
        std::set<unsigned> peers;
        for (unsigned i=0;i<count;++i) {
            unsigned key;
            if (!read(key)) return false;
            peers.insert(key);
        }
        // Replace the entire old row, including when the new list is empty.
        auto next=mLink.mLobby?std::make_shared<GSMConnection::Lobby>(*mLink.mLobby)
                               :std::make_shared<GSMConnection::Lobby>();
        next->connections[id]=std::move(peers);
        mLink.mLobby=std::move(next);
        return true;
    }
    // 0xae9360 removes voice membership before erasing the transport peer.
    auto* peer=mLink.Peer(id);
    auto lobby=mLink.mLobby;
    if (peer || (lobby && lobby->recipients.count(id))) {
        if (lobby && lobby->removeVoice) lobby->removeVoice(id);
        mLink.SetPeer(id,nullptr);
        if (mLink.mLobby && mLink.mLobby->recipients.count(id)) {
            auto next=std::make_shared<GSMConnection::Lobby>(*mLink.mLobby);
            next->recipients.erase(id);
            mLink.mLobby=std::move(next);
        }
        if (peer) peer->Disconnect();
    }
    return true;
}
} // namespace Moho
