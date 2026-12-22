#include "SteamConnectionCallback.h"
#include "gpg/Log.h"
#include <cstring>
#include <utility>

namespace Moho {
namespace {
template<class T>
T Field(const void* payload,unsigned offset=0) {
    T result{};
    if (payload) std::memcpy(&result,static_cast<const char*>(payload)+offset,sizeof(T));
    return result;
}
}

SteamConnectionCallbacks::SteamConnectionCallbacks(SteamLobbyEvents& lobby,Callback::Watch watch)
    :mLobby(lobby),mWatch(std::move(watch)) {}

SteamConnectionCallback::SteamConnectionCallback(SteamConnectionCallbacks& owner,Event type)
    :mOwner(owner),mType(type) {
    if (!Result()) Register();
}
SteamConnectionCallback::~SteamConnectionCallback() {
    auto current=Pending();
    if ((current || mRegistered) && mOwner.mWatch) mOwner.mWatch(*this,current,false);
}
unsigned SteamConnectionCallback::Size() const {
    switch (mType) {
    case ServersConnected: return 1;
    case ServersDisconnected: return 4;
    case CurrentPlayers: return 8;
    case LobbyEnter: return 24;
    default: return 16;
    }
}
void SteamConnectionCallback::Register() {
    if (Result() || !mOwner.mWatch) return;
    if (mRegistered) mOwner.mWatch(*this,0,false);
    mRegistered=false;
    mOwner.mWatch(*this,0,true);
    mRegistered=true;
}
void SteamConnectionCallback::Set(Request request) {
    if (!Result()) return;
    if (auto old=Pending();old && mOwner.mWatch) mOwner.mWatch(*this,old,false);
    mRequest=request;
    if (request && mOwner.mWatch) mOwner.mWatch(*this,request,true);
}
void SteamConnectionCallback::Run(const void* payload) {
    if (Result()) mRequest=0;
    Dispatch(payload,false);
}
void SteamConnectionCallback::Run(const void* payload,bool failed,Request request) {
    if (Result()) {
        if (!mRequest.compare_exchange_strong(request,0)) return;
        Dispatch(payload,failed);
    } else Dispatch(payload,false);
}
void SteamConnectionCallback::Dispatch(const void* data,bool failed) {
    using Id=std::uint64_t;
    switch (mType) {
    case CurrentPlayers:                                                       // 0xaffa20
        if (!failed && Field<unsigned char>(data)) {
            int count=Field<int>(data,4);
            mOwner.currentPlayers=count;
            gpg::LOG_Printf("STEAM STATS: There are %d people playing this game right now!!!!!!",count);
        } else {
            mOwner.currentPlayers=0;
            gpg::LOG_Printf("STEAM STATS: Unable to get number of current players");
        }
        break;
    case ServersConnected:                                                     // 0xb031b0
        gpg::LOG_Printf("Connected to Steam successfully\n");
        mOwner.connected=true;
        break;
    case ServersDisconnected:                                                  // 0xb031d0
        mOwner.connected=false;
        gpg::LOG_Printf("Logged out of Steam\n");
        break;
    case Invite:
        if (data) mOwner.mLobby.OnInviteAccepted(Field<Id>(data),Field<Id>(data,8));
        break;
    case LobbyCreated:
        if (data) mOwner.mLobby.OnLobbyCreated(Field<Id>(data,8),Field<unsigned>(data),failed);
        break;
    case LobbyEnter:
        if (data) mOwner.mLobby.OnLobbyEntered(Field<Id>(data),Field<unsigned>(data,16),failed);
        break;
    case LobbyDataUpdate:                                                      // 0xb00220
        if (data) gpg::LOG_Printf("OnLobbyDataChange: %d",Field<int>(data,8));
        break;
    }
}
} // namespace Moho
