#include "GSMConnectionAdapter.h"
#include "GSMConnection.h"
#include "GSMDataCopy.h"
#include "GSMGameMessage.h"
#include "GSMMessageFields.h"
#include "GSMPlayerMessage.h"
#include "GameSessionManager.h"
#include "NetConnector.h"
#include "gpg/Log.h"
#include "gpg/Time.h"
#include <algorithm>

namespace Moho {
bool GSMConnectionAdapter::Joined(const CMessage& message,INetConnection& source) { // 0xae8b40
    std::unique_lock lock(mLink.mMutex);
    if (std::find(mPending.begin(),mPending.end(),&source)==mPending.end()) return true;
    auto lobby=mLink.mLobby;
    const auto mode=lobby?lobby->mode:0;
    const auto host=lobby?lobby->hostId:0;
    CMessageStream stream(message);
    unsigned id;
    GSMGameData game;
    if (!gsm_message::Reader{stream}(id) || !ReadGSMGameData(stream,game,mode)) return false;
    ErasePending(source,false);
    mLink.mPeers.emplace(host,&source);
    mEstablished.push_back(host);

    GSMPlayerData local;
    // The original keeps scanning after a matching entry, selecting the
    // last matching player for the local record.
    for (const auto& entry:game.mPlayers) {
        if (entry.second.mUnknown10==id) {
            local=entry.second;
            gsm::RoundPlayer(local);
        }
    }
    if (auto manager=mLink.mCurrent) {
        lock.unlock();
        manager->NotifyJoin(true,0,game,local);
        lock.lock();
    } else if (mode==3) {
        auto manager=hooks.createManager?hooks.createManager():nullptr;
        if (!manager) return false;
        mLink.mCurrent=manager;
        lock.unlock();
        manager->PrepareJoin(game,local);
        lock.lock();
    }

    if (mode==3) {
        auto* record=GameSessionManager::FindPlayer(game,host);
        if (!record) return false;
        auto player=*record;
        gsm::RoundPlayer(player);
        // This is notification after acceptance. Validation's return value
        // no longer gates membership as it does on the hosting side.
        if (hooks.validate) hooks.validate(player);
        if (hooks.joinedProvider) hooks.joinedProvider(mLink.mCurrent);
        if (hooks.addVoice) hooks.addVoice(player,source);
        if (hooks.joinResult) hooks.joinResult(true,0,mLink.mCurrent);
    }
    mLink.mPhase=3;
    SendConnections();
    return true;
}

bool GSMConnectionAdapter::Advertised(const CMessage& message) {              // 0xae9000
    std::unique_lock lock(mLink.mMutex);
    CMessageStream stream(message);
    GSMPlayerData remote;
    if (!ReadGSMPlayerData(stream,remote)) return false;
    auto connector=mLink.mConnector.lock();
    if (!connector) {
        gpg::LOG_Printf("No connector when there should be one");
        return true;
    }

    const bool platform=mLink.mLobby && mLink.mLobby->mode==3;
    std::uint64_t platformId=0;
    std::uint32_t address=0;
    std::uint16_t port=0;
    gsm_message::Reader read{stream};
    if (platform) {
        if (!read(platformId)) return false;                                  // 0xaf5e20
    } else if (!read(address) || !read(port)) return false;

    auto manager=mLink.mCurrent;
    auto local=mDummy.mUnknown10;
    if (manager) {
        auto owner=manager->weak_from_this().lock();
        lock.unlock();
        local=manager->LocalPlayer().mUnknown10;
        lock.lock();
    } else {
        gpg::LOG_Printf("No GSM. Using Dummy Player Data in ConnectionAdapter::GetLocalPlayerData");
    }
    const bool outgoing=local<remote.mUnknown10;
    INetConnection* peer;
    if (platform)
        peer=outgoing?connector->Connect(platformId):connector->Accept(platformId);
    else
        peer=outgoing?connector->Connect(address,port):connector->Accept(address,port);
    if (!peer) return false;
    AddPending(*peer,gpg::time::GetTicks(),remote.mUnknown10);
    return true;
}
} // namespace Moho
