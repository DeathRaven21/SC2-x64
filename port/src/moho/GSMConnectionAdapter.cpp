#include "GSMConnectionAdapter.h"
#include "GSMConnection.h"
#include "GSMDataCopy.h"
#include "GSMGameMessage.h"
#include "GSMMessageFields.h"
#include "GSMPlayerMessage.h"
#include "GameSessionManager.h"
#include "gpg/Log.h"

namespace Moho {
GSMConnectionAdapter& GSMConnection::Adapter() {
    std::lock_guard lock(mMutex);
    if (!mAdapter) mAdapter=std::make_shared<GSMConnectionAdapter>(*this);
    return *mAdapter;
}

void GSMConnectionAdapter::Receive(CMessage& message,CMessageDispatcher& dispatcher) {
    // Only registered on INetConnection dispatchers.
    Receive(message,static_cast<INetConnection*>(&dispatcher));
}

bool GSMConnectionAdapter::Receive(const CMessage& message,INetConnection* from) {
    switch (message.Type()) {
    case 0x84:
        return from && Joined(message,*from);
    case 0x85:
        return Advertised(message);
    case 0x82:
        return from && JoinRequest(message,*from);
    case 0x6f: case 0x70: case 0x71: case 0x83: case 0x86: case 0x87:
        return from && PendingMessage(message,*from);
    case 0x88: case 0x89: case 0x99: case 0x9c:
        return PeerMessage(message,from);
    case 0x8a: case 0x8c: case 0x8e: case 0x90: case 0x92: case 0x94: case 0x9b:
        return Notice(message);
    case 0x8d: case 0x8f: case 0x91: case 0x93: case 0x9a:
        return Request(message,from);
    case 0x95: case 0x96: case 0x97: case 0x98:
        return Finalize(message,from);
    case 0x9d:
        return true;
    default:
        gpg::LOG_Printf("ConnectionAdapter: Ignoring unrecognized connection message w/ type %d",
                        int(message.Type()));
        return false;
    }
}

bool GSMConnectionAdapter::Notice(const CMessage& message) {
    CMessageStream stream(message);
    gsm_message::Reader read{stream};
    if (message.Type()==0x8c) {                                              // 0xae8800
        std::unique_lock lock(mLink.mMutex);
        const unsigned mode=mLink.mLobby?mLink.mLobby->mode:0;
        lock.unlock();
        GSMGameData game;
        if (!ReadGSMGameData(stream,game,mode)) return false;
        lock.lock();
        if (mLink.mCurrent) mLink.mCurrent->UpdateGame(game);
        return true;
    }
    GSMPlayerData player;
    if (message.Type()==0x8a || message.Type()==0x8e) {
        if (!ReadGSMPlayerData(stream,player)) return false;
        gsm::RoundPlayer(player);
    }
    if (message.Type()==0x8a) {                                              // 0xae60b0
        unsigned char channel;
        std::string text;
        if (!read(channel) || !read(text)) return false;
        std::lock_guard lock(mLink.mMutex);
        if (mLink.mCurrent) mLink.mCurrent->NotifyChat(player,channel,text.c_str());
        return true;
    }

    unsigned reason;
    if (!read(reason)) return false;
    std::lock_guard lock(mLink.mMutex);
    auto manager=mLink.mCurrent;
    if (!manager) {
        if (message.Type()==0x8e)
            gpg::LOG_Printf("No GSM. Using Dummy Player Data in ConnectionAdapter::GetLocalPlayerData");
        return true;
    }
    if (message.Type()==0x8e) {                                              // 0xae62b0
        if (player.mUnknown10==manager->LocalPlayer().mUnknown10)
            manager->NotifyState6();
        else
            manager->NotifyRemoved(player,reason);
    } else {
        // 0xae6850, 0xae6b30, 0xae6e80 and 0xae71d0 share event 11.
        manager->NotifyPlayer(reason);
    }
    return true;
}

bool GSMConnectionAdapter::Request(const CMessage& message,INetConnection* from) {
    std::unique_lock lock(mLink.mMutex);
    CMessageStream stream(message);
    gsm_message::Reader read{stream};
    GSMPlayerData player;
    unsigned reason=0;
    auto manager=mLink.mCurrent;
    bool host=manager && mLink.mPhase==1;
    if (message.Type()==0x93) {                                              // 0xae6f50
        GSMGameData decoded;
        unsigned source;
        if (!ReadGSMGameData(stream,decoded,mLink.mLobby?mLink.mLobby->mode:0)
            || !read(source)) return false;
        if (host) {
            GSMGameData game;
            gsm::AssignGame(game,decoded);
            lock.unlock();
            if (manager->SubmitGame(game,source)) return true;
            lock.lock();
        }
    } else {
        if (!ReadGSMPlayerData(stream,player)) return false;
        gsm::RoundPlayer(player);
        if (message.Type()==0x8d) {                                          // 0xae6430
            if (host) {
                reason=0x20;
                lock.unlock();
                manager->RemovePlayer(player,reason);
            }
            return true;
        }
        if (message.Type()==0x8f) {                                          // 0xae65c0
            unsigned char slot;
            if (!read(slot)) return false;
            if (host) {
                lock.unlock();
                if (manager->RequestMove(player,slot,reason)) return true;
                lock.lock();
            }
        } else if (message.Type()==0x9a) {                                   // 0xae6920
            if (host && manager->Observe(player,reason)) return true;
        } else {                                                            // 0xae6c00
            unsigned source;
            if (!read(source)) return false;
            if (host) {
                lock.unlock();
                if (manager->SubmitPlayer(player,source)) return true;
                lock.lock();
            }
        }
    }

    if (!from) return false;
    if (!host) reason=0x10;
    CMessage response(message.Type()+1);
    CMessageStream output(response);
    if (!gsm_message::Writer{output}(reason)) return false;
    from->Send(response);
    return true;
}

bool GSMConnectionAdapter::Finalize(const CMessage& message,INetConnection* from) {
    std::unique_lock lock(mLink.mMutex);
    auto manager=mLink.mCurrent;
    if (message.Type()==0x95) {                                              // 0xae72a0
        if (!manager || !from) return false;
        CMessage reply(0x96);
        CMessageStream output(reply);
        if (!WriteGSMPlayerData(output,manager->LocalPlayer())) return false;
        from->Send(reply);
        // The reply is sent before asking the manager to launch.
        if (mLink.mCurrent) mLink.mCurrent->Launch();
        return true;
    }
    if (message.Type()==0x98) {                                              // 0xae7600
        if (mLink.mPhase==3 && manager) {
            lock.unlock();
            manager->Launch(true);
            lock.lock();
        }
        auto lobby=mLink.mLobby;
        if (lobby && lobby->mode==3 && lobby->launchProvider) lobby->launchProvider();
        mLink.mPhase=4;
        return true;
    }

    CMessageStream stream(message);
    GSMPlayerData player;
    if (!ReadGSMPlayerData(stream,player)) return false;
    if (!manager) return true;
    if (message.Type()==0x96) {                                              // 0xae73b0
        player.mUnknown2D=player.mUnknown2E=true;
        manager->SubmitPlayer(player,player.mUnknown10);
    } else {                                                                // 0xae74d0
        unsigned reason=0x20;
        manager->HandleRemoval(player,reason);
    }
    return true;
}
} // namespace Moho
