#include "GSMConnectionAdapter.h"
#include "GSMConnection.h"
#include "GSMGameMessage.h"
#include "GSMMessageFields.h"
#include "GSMPlayerMessage.h"
#include "GameSessionManager.h"
#include "gpg/Log.h"
#include <algorithm>

namespace Moho {
namespace {
bool Reject(INetConnection& peer,unsigned reason) {
    CMessage message(0x83);
    CMessageStream stream(message);
    if (!gsm_message::Writer{stream}(reason)) return false;
    peer.Send(message);
    peer.Disconnect();
    return true;
}

bool Advertise(INetConnection& recipient,const GSMPlayerData& value,
               const INetConnection& endpoint,unsigned mode) {
    CMessage message(0x85);
    CMessageStream stream(message);
    if (!WriteGSMPlayerData(stream,value)) return false;
    gsm_message::Writer write{stream};
    if (mode==3) {
        if (!write(endpoint.SteamId())) return false;                         // 0xaf5df0
    } else if (!write(endpoint.Address()) || !write(endpoint.Port())) {       // 0xaf5e80
        return false;
    }
    recipient.Send(message);
    return true;
}
} // namespace

bool GSMConnectionAdapter::JoinRequest(const CMessage& message,INetConnection& source) { // 0xae78e0
    std::unique_lock lock(mLink.mMutex);
    if (std::find(mPending.begin(),mPending.end(),&source)==mPending.end()) return true;
    ErasePending(source,true);
    if (mLink.mPhase==2) {
        gpg::LOG_Printf("LOBMSG_Join received from the person I am joining. We both fail.");
        FailedJoin(0x80);
        if (hooks.joinResult) hooks.joinResult(false,0x80,nullptr);
        return true;
    }
    if (!hooks.providerReady || !hooks.providerReady()) {
        gpg::LOG_Printf("LOBMSG_Join received before lobby is fully created");
        return Reject(source,0x80);
    }

    CMessageStream stream(message);
    GSMPlayerData player;
    if (!ReadGSMPlayerData(stream,player)) return false;
    if (player.mUnknown10==~0u) player.mUnknown10=mNextPlayerId++;
    else if (mLink.mPeers.count(player.mUnknown10)) return Reject(source,0x100);

    auto manager=mLink.mCurrent;
    if (!manager) return false;
    GSMGameData game;
    manager->ReadGame(game);
    if (player.mUnknown08!=game.mUnknown10) return Reject(source,0x2000);
    if (player.mUnknown3C!=game.mUnknown1B7) return Reject(source,0x4000);

    unsigned reason=0;
    if (!manager->AdmitPlayer(player,reason)) return Reject(source,reason);
    // Validation runs after the roster callback, including on rejection.
    if (hooks.validate && !hooks.validate(player)) return Reject(source,reason|0x80);
    const auto id=player.mUnknown10;
    mLink.mPeers.emplace(id,&source);
    mEstablished.push_back(id);
    if (hooks.addVoice) hooks.addVoice(player,source);

    CMessage accepted(0x84);
    CMessageStream output(accepted);
    if (!gsm_message::Writer{output}(id)) return false;
    lock.unlock();
    manager->ReadGame(game);
    lock.lock();
    const auto mode=mLink.mLobby?mLink.mLobby->mode:0;
    if (!WriteGSMGameData(output,game,mode)) return false;
    source.Send(accepted);

    // At the new peer's position in ascending ID order, send it all other
    // endpoints. Every other position gets a message about the newcomer.
    const auto peers=mLink.mPeers;
    for (const auto& target:peers) {
        if (target.first!=id) {
            if (!Advertise(*target.second,player,source,mode)) return false;
            continue;
        }
        for (const auto& other:peers) {
            if (other.first==id) continue;
            lock.unlock();
            const auto* record=manager->FindPlayer(other.first);
            lock.lock();
            if (record && !Advertise(*target.second,*record,*other.second,mode)) return false;
        }
    }
    manager->ReadGame(game);
    return mLink.Publish(game);
}
} // namespace Moho
