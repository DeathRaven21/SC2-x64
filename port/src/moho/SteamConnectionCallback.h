#pragma once
#include "SteamCallbackQueue.h"
#include <atomic>

namespace Moho {
class SteamConnectionCallbacks;

// As with SteamSessionCallback, the service owns delivery and stops sending
// when unregistered. The original payloads have fixed sizes on both builds.
class SteamConnectionCallback {
public:
    enum Event : unsigned {
        ServersConnected=101,ServersDisconnected=103,Invite=333,
        LobbyEnter=504,LobbyDataUpdate=505,LobbyCreated=513,CurrentPlayers=1107
    };
    using Request=std::uint64_t;
    using Watch=std::function<void(SteamConnectionCallback&,Request,bool)>;
    SteamConnectionCallback(SteamConnectionCallbacks&,Event);
    ~SteamConnectionCallback();
    SteamConnectionCallback(const SteamConnectionCallback&)=delete;
    SteamConnectionCallback& operator=(const SteamConnectionCallback&)=delete;
    unsigned Id() const { return mType; }
    unsigned Size() const;
    bool Server() const { return mType==ServersConnected || mType==ServersDisconnected; }
    Request Pending() const { return mRequest.load(); }
    void Set(Request);
    void Register();
    void Run(const void* payload);
    void Run(const void* payload,bool failed,Request request);
private:
    bool Result() const { return !Server() && mType!=Invite; }
    void Dispatch(const void*,bool);
    SteamConnectionCallbacks& mOwner;
    Event mType;
    bool mRegistered=false;
    std::atomic<Request> mRequest{0};
};

class SteamConnectionCallbacks {
    friend class SteamConnectionCallback;
    using Callback=SteamConnectionCallback;
    SteamLobbyEvents& mLobby;
    Callback::Watch mWatch;
public:
    explicit SteamConnectionCallbacks(SteamLobbyEvents&,Callback::Watch);
    std::atomic<bool> connected{false};
    std::atomic<int> currentPlayers{0};
    Callback players{*this,Callback::CurrentPlayers};
    Callback serversConnected{*this,Callback::ServersConnected};
    Callback serversDisconnected{*this,Callback::ServersDisconnected};
    Callback created{*this,Callback::LobbyCreated};
    Callback entered{*this,Callback::LobbyEnter};
    Callback data{*this,Callback::LobbyDataUpdate};
    Callback invite{*this,Callback::Invite};
};
} // namespace Moho
