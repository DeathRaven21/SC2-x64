#include "GSMConnectionAdapter.h"
#include "GSMConnection.h"
#include "GSMDataCopy.h"
#include "GSMMessageFields.h"
#include "GSMPlayerMessage.h"
#include "GameSessionManager.h"
#include "gpg/Log.h"
#include <algorithm>

namespace Moho {
void GSMConnectionAdapter::Reset() {
    std::lock_guard lock(mLink.mMutex);
    mNextPlayerId=1;
    mPending.clear();
    mTimers.clear();
    mIds.clear();
}

void GSMConnectionAdapter::BeginJoin(const GSMPlayerData& player,bool reportFailure) {
    std::lock_guard lock(mLink.mMutex);
    mJoining=player;
    gsm::RoundPlayer(mJoining);
    mReportFailure=reportFailure;
    mLink.mPhase=2;
}

void GSMConnectionAdapter::AddPending(INetConnection& peer,std::uint64_t timestamp,
                                      std::optional<unsigned> id) {
    std::lock_guard lock(mLink.mMutex);
    peer.Register(110,120,*this);
    mPending.push_back(&peer);
    mTimers.emplace(&peer,timestamp);
    if (id) mIds.emplace(&peer,*id);
}

std::vector<INetConnection*> GSMConnectionAdapter::Pending() const {
    std::lock_guard lock(mLink.mMutex);
    return {mPending.begin(),mPending.end()};
}
std::optional<std::uint64_t> GSMConnectionAdapter::PendingSince(INetConnection& peer) const {
    std::lock_guard lock(mLink.mMutex);
    auto it=mTimers.find(&peer);
    if (it==mTimers.end()) return {};
    return it->second;
}
std::optional<unsigned> GSMConnectionAdapter::PendingId(INetConnection& peer) const {
    std::lock_guard lock(mLink.mMutex);
    auto it=mIds.find(&peer);
    if (it==mIds.end()) return {};
    return it->second;
}
std::vector<unsigned> GSMConnectionAdapter::Established() const {
    std::lock_guard lock(mLink.mMutex);
    return {mEstablished.begin(),mEstablished.end()};
}
bool GSMConnectionAdapter::CloseQueued() const {
    std::lock_guard lock(mLink.mMutex);
    return mCloseQueued;
}

void GSMConnectionAdapter::ErasePending(INetConnection& peer,bool eraseId) {
    mTimers.erase(&peer);
    if (eraseId) mIds.erase(&peer);
    auto pos=std::find(mPending.begin(),mPending.end(),&peer);
    if (pos!=mPending.end()) mPending.erase(pos);
}

void GSMConnectionAdapter::FailedJoin(unsigned reason) {                     // 0xae8690
    std::unique_lock lock(mLink.mMutex);
    mLink.mPhase=0;
    auto lobby=mLink.mLobby;
    if (lobby && lobby->mode==3 && hooks.leaveProvider) hooks.leaveProvider();
    if (auto manager=mLink.mCurrent) {
        lock.unlock();
        manager->NotifyJoin(false,reason,GSMGameData{},GSMPlayerData{});
        lock.lock();
    }
    gpg::LOG_Printf("QueueCloseConnector");
    mCloseQueued=true;
}

void GSMConnectionAdapter::Disconnected(INetConnection& peer) {
    std::lock_guard lock(mLink.mMutex);
    LostConnection(peer);
}

void GSMConnectionAdapter::LostConnection(INetConnection& peer) {             // 0xaea110
    std::unique_lock lock(mLink.mMutex);
    if (mLink.mPhase==2 && std::find(mPending.begin(),mPending.end(),&peer)!=mPending.end()) {
        if (mReportFailure && hooks.joinResult) hooks.joinResult(false,0x80,nullptr);
        FailedJoin(0x80);
        ErasePending(peer,true);
    }
    auto pos=std::find_if(mLink.mPeers.begin(),mLink.mPeers.end(),
                          [&](const auto& entry){ return entry.second==&peer; });
    if (pos==mLink.mPeers.end()) return;
    const auto id=pos->first;
    GSMGameData game;
    auto manager=mLink.mCurrent;
    if (manager) manager->ReadGame(game);
    auto player=GameSessionManager::FindPlayer(game,id);
    const unsigned phase=mLink.mPhase;
    auto lobby=mLink.mLobby;
    if ((phase==1 || phase==3) && lobby) {
        if (player && lobby->removeProvider) lobby->removeProvider(*player);
        if (lobby->removeVoice) lobby->removeVoice(id);
    }
    mLink.mPeers.erase(id);
    if (phase==1 && player) {
        mLink.Remove(*player,0x80);
    } else if (phase==3 && id==(lobby?lobby->hostId:0) && manager) {
        lock.unlock();
        manager->NotifyState5();
    }
}

bool GSMConnectionAdapter::PendingMessage(const CMessage& message,INetConnection& peer) {
    if (message.Type()==0x70 || message.Type()==0x71) {
        LostConnection(peer);
        return true;
    }
    std::lock_guard lock(mLink.mMutex);
    const bool pending=std::find(mPending.begin(),mPending.end(),&peer)!=mPending.end();
    if (message.Type()==0x6f) {                                              // 0xae9710
        if (!pending) return true;
        peer.Register(130,200,*this);
        if (mLink.mPhase==2) {
            CMessage request(0x82);
            CMessageStream output(request);
            if (!WriteGSMPlayerData(output,mJoining)) return false;
            peer.Send(request);
        } else if (mLink.mPhase==3) {
            return Introduce(peer,false);
        }
        return true;
    }

    CMessageStream stream(message);
    if (message.Type()==0x83) {                                              // 0xae84c0
        unsigned reason;
        if (!gsm_message::Reader{stream}(reason)) return false;
        if (pending) {
            // Rejection removes the timer but leaves the ID entry alone.
            ErasePending(peer,false);
            FailedJoin(reason);
            if (hooks.joinResult) hooks.joinResult(false,reason,nullptr);
        }
        return true;
    }

    // 0xae88e0. Both introduction opcodes attempt the same transition.
    // The initial opcode also replies when no pending row was found.
    gpg::LOG_Printf(message.Type()==0x86?"LOBMSG_Introduction: 0x%08x":"LOBMSG_IntroductionResponse: 0x%08x",
                    unsigned(reinterpret_cast<std::uintptr_t>(&peer)));
    if (pending) {
        GSMPlayerData player;
        if (!ReadGSMPlayerData(stream,player)) return false;
        if (!hooks.validate || hooks.validate(player)) {
            ErasePending(peer,true);
            mLink.mPeers.emplace(player.mUnknown10,&peer);
            mEstablished.push_back(player.mUnknown10);
            if (hooks.addVoice) hooks.addVoice(player,peer);
            SendConnections();
        }
    }
    return message.Type()!=0x86 || Introduce(peer,true);
}
} // namespace Moho
