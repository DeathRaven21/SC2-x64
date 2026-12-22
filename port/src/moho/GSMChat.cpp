#include "GSMConnection.h"
#include "GSMConnectionAdapter.h"
#include "GameSessionManager.h"
#include "GSMPlayerMessage.h"
#include "GSMMessageFields.h"
#include "ClientManager.h"
#include "gpg/Log.h"
#include <cstring>

namespace Moho {
namespace {
bool WriteChat(CMessage& message,const GSMPlayerData& player,std::uint8_t channel,const char* text) {
    CMessageStream out(message);
    if (!WriteGSMPlayerData(out,player) || !gsm_message::Writer{out}(channel)) return false;
    if (!text) text="";
    const auto len=std::strlen(text);
    return len<UINT32_MAX && out.WriteBlock(text,unsigned(len+1));             // 0xae4d20
}
}

bool GSMConnection::SendChatTo(unsigned id,const char* text) {
    std::lock_guard lock(mMutex);
    if (!Peer(id) && (!mLobby || !mLobby->recipients.count(id))) {
        gpg::LOG_Printf("Unable to send chat to player %d because we are not connected to them",int(id));
        return false;
    }
    CMessage message(0x8a);
    return WriteChat(message,Adapter().LocalPlayer(),8,text) && SendTo(id,message);
}

bool GSMConnection::SendChat(const char* text,unsigned char channel,
                             const std::function<IClientManager*()>& getClients) {
    std::unique_lock lock(mMutex);
    if (mPhase==1 || mPhase==3) {
        // Lobby broadcasts always carry channel 1 and a terminated string.
        CMessage message(0x8a);
        if (!WriteChat(message,Adapter().LocalPlayer(),1,text)) return false;
        Broadcast(message);
        return true;
    }
    lock.unlock();
    if (!getClients) {
        gpg::LOG_Printf("ConnectionAdapter::SendChat: No active session.");
        return false;
    }
    auto* clients=getClients();
    if (!clients) {
        gpg::LOG_Printf("ConnectionAdapter::SendChat: No client manager.");
        return false;
    }

    lock.lock();
    const auto local=Adapter().LocalPlayer();
    GSMGameData game;
    if (!mCurrent || !mCurrent->ReadGame(game)) return true;
    lock.unlock();
    // A match uses each remote client's payload path. The terminator is
    // omitted and -1 means the local player has no team.
    const std::string payload(text?text:"");
    if (payload.size()>UINT32_MAX) return false;
    for (const auto& entry:game.mPlayers) {
        const auto& p=entry.second;
        auto* target=clients->FindClient(p.mUnknown10);
        if (!target) continue;
        auto* self=clients->LocalClient();
        if (!self || p.mUnknown10==self->mId) continue;
        if (channel==1 || (channel==2 && local.mUnknown24!=-1 && p.mUnknown24==local.mUnknown24))
            target->SendPayload(payload.data(),unsigned(payload.size()));
    }
    return true;
}
} // namespace Moho

bool GameSessionManager::SendChat(unsigned char channel,const char* text,
                                  const std::function<Moho::IClientManager*()>& clients) {
    if (channel==1 || channel==2) {
        std::unique_lock lock(mMutex);
        auto transport=mTransport;
        lock.unlock();
        if (transport && transport->connection)
            transport->connection->SendChat(text,channel,clients);
    }
    return true;
}
