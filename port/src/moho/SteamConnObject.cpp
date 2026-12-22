#include "SteamConnObject.h"
#include "gpg/Log.h"
#include "gpg/Time.h"
#include <utility>

namespace Moho {
SteamConnectionMonitor::Services SteamConnObject::MonitorServices() {
    SteamConnectionMonitor::Services s;
    s.worker=mServices.monitor;
    s.runCallbacks=mServices.games.runCallbacks;
    s.connected=[this] { return Connected(); };
    s.initialize=mServices.initialize;
    s.localUser=mServices.friends.localUser;
    s.onConnected=[this] { OnConnected(); };
    s.onDisconnected=[this] { OnDisconnected(); };
    return s;
}
InviteAccepter::Services SteamConnObject::InvitationServices() {
    auto s=mServices.invites;
    s.local=[this] { return Player(); };
    return s;
}
SteamConnObject::SteamConnObject(Services services)
    :mServices(std::move(services)),
     mCreatedAt(mServices.ticks?mServices.ticks():gpg::time::GetTicks()),
     mCallbacks(mEvents,mServices.watch),mInvites(InvitationServices()),
     mGames(mServices.games),mFriends(mServices.friends),mMonitor(MonitorServices()) {
    auto& events=mEvents.Callbacks();
    events.lobbyCreated=[this](Id lobby,unsigned result) {
        std::lock_guard lock(mMutex);
        mLobby.Created(mServices,Player(),mPending,lobby,result);
    };
    events.lobbyEntered=[this](Id lobby,bool failed) { Entered(lobby,failed); };
    events.launchedFromInvite=[this](Id id) { mInvites.Accept(id); };
    events.inviteAccepted=[this](Id sender,Id lobby) { Accept(sender,lobby); };

    // The original passes its wide directory buffer to a narrow %s format.
    auto directory=mServices.directory?mServices.directory():std::wstring{};
    gpg::LOG_Printf("%s",reinterpret_cast<const char*>(directory.c_str()));
    if (mServices.initialize && mServices.initialize() && mServices.friends.localUser &&
        std::uint32_t(mServices.friends.localUser())) {
        OnConnected();
    } else if (mServices.showError) {
        mServices.showError("Unable to start. Possible reason is that Steam is not running",
                            "Connection failed");
    }
    if (mServices.monitorEnabled && mServices.monitorEnabled()) mMonitor.Start();
}
SteamConnObject::~SteamConnObject() {
    std::lock_guard lock(mMutex);
    if (mServices.shutdown) mServices.shutdown();
}

void SteamConnObject::Warn(int,const char* message) {
    if (message) gpg::LOG_Printf("%s",message);
}
void SteamConnObject::LeaveLocal(unsigned prefix) {
    FriendFinder::Session session;
    auto id=mServices.friends.localUser?mServices.friends.localUser():0;
    if (mServices.friends.gamePlayed && mServices.friends.gamePlayed(id,session) &&
        IsValidSteamId(session.lobby)) {
        if (mServices.leaveLobby) mServices.leaveLobby(session.lobby);
        // Both diagnostics print the stored lobby, not the one queried above.
        gpg::LOG_Printf("%u SteamMatchmaking()->LeaveLobby( %llu )",prefix,
                        static_cast<unsigned long long>(mLobby.id));
    }
}
void SteamConnObject::OnConnected() {
    std::lock_guard lock(mMutex);
    if (!mServices.subscribed || !mServices.subscribed()) {
        if (mServices.subscriptionDenied) mServices.subscriptionDenied(true);
        gpg::LOG_Printf("Buy the game.");
        return;
    }
    if (mServices.installed && (mServices.installed(0x9cc7) ||
        mServices.installed(0x9cc8) || mServices.installed(0x9cbd))) mDLC1=true;
    mCallbacks.connected=true;
    if (mServices.warningHook) mServices.warningHook(Warn);
    mCallbacks.players.Set(mServices.numberOfPlayers?mServices.numberOfPlayers():0);
    if (Connected()) LeaveLocal(12);
    if (mServices.createStats) mServices.createStats();
    if (mServices.createAchievements) mServices.createAchievements();
    if (mServices.createLeaderboards) mServices.createLeaderboards();
}
void SteamConnObject::OnDisconnected() {
    mGames.Stop();
    mFriends.Stop();
    std::lock_guard lock(mMutex);
    mCallbacks.connected=false;
}
bool SteamConnObject::Acknowledge() const {
    std::lock_guard lock(mMutex);
    return true;
}
bool SteamConnObject::InGame() const {
    std::lock_guard lock(mMutex);
    return mLobby.state==6;
}
void SteamConnObject::SetInviteReady(bool ready) { mInvites.SetReady(ready); }
void SteamConnObject::Accept(Id sender,Id lobby) {
    GSMGameData current;
    if (InGame() && mServices.readGame && mServices.readGame(current) && current.mUnknown1A5) {
        gpg::LOG_Printf("Ignoring invitation becuase we are playign a ranked game.");
        return;
    }
    mInvites.Accept(sender,lobby);
}
FrontendPlayer SteamConnObject::Player() const {
    FrontendPlayer local;
    local.platform=Connected();
    local.userID=mServices.friends.localUser;
    local.displayName=mServices.friends.persona;
    if (!local.userID) local.userID=[] { return Id{}; };
    if (!local.displayName) local.displayName=[](Id) { return std::string{}; };
    return local;
}
std::string SteamConnObject::PlayerName() const {
    return Player().PlatformName().Text();
}
std::string SteamConnObject::LocalIdText() const {
    if (!Connected()) return "unknown";
    auto id=mServices.friends.localUser?mServices.friends.localUser():0;
    return std::to_string(std::int32_t(id));
}
void SteamConnObject::Overlay(const char* name) const {
    if (Connected() && mServices.overlay) mServices.overlay(name);
}
void SteamConnObject::Leaderboards() const {
    if (!Connected()) return;
    auto language=mServices.language?mServices.language():std::string{};
    std::string address="http://steamcommunity.com/stats/SupremeCommander2/leaderboards/?l=";
    address+=language.c_str();
    if (mServices.overlayWeb) mServices.overlayWeb(address.c_str());
}
void SteamConnObject::Chat() const {
    if (Connected() && mServices.overlayUser) mServices.overlayUser("chat",0x017000000015835aULL);
}
void SteamConnObject::ShowProfile(Id id) const {
    if (Connected() && mServices.overlayUser) mServices.overlayUser("steamid",id);
}
void SteamConnObject::Close() {
    std::lock_guard lock(mMutex);
    if (mServices.shutdownVoice) mServices.shutdownVoice();
    if (mLobby.state==3 || mLobby.state==5 || mLobby.state==4) Leave(10,mLobby.id);
    if (mServices.shutdownVoice) mServices.shutdownVoice();
    mLobby.state=0;
    if (!mRetainProgress) mLobby.progress=mLobby.kind=0;
    mRetainProgress=false;
    if (Connected()) LeaveLocal(11);
}
} // namespace Moho
