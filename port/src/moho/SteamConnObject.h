#pragma once
#include "FriendFinder.h"
#include "InviteAccepter.h"
#include "SteamConnectionCallback.h"
#include "SteamConnectionMonitor.h"

namespace Moho {
class GSMConnection;
class GSMCallbacks;
class SteamConnObject {
public:
    using Id=std::uint64_t;
    using Warning=void(*)(int,const char*);
    struct Services {
        // Platform delivery and reporting are borrowed for this lifetime.
        SteamConnectionCallback::Watch watch;
        GameFinder::Services games;
        FriendFinder::Services friends;
        InviteAccepter::Services invites;
        AsyncThreadedNetworkCall::Services monitor;
        std::function<std::int64_t()> ticks;
        std::function<std::wstring()> directory;
        std::function<void(const char*,const char*)> showError;
        std::function<bool()> initialize;
        std::function<void()> shutdown;
        std::function<bool()> monitorEnabled;
        std::function<bool()> subscribed;
        std::function<void(bool)> subscriptionDenied;
        std::function<bool(unsigned)> installed;
        std::function<void(Warning)> warningHook;
        std::function<Id()> numberOfPlayers;
        std::function<void(Id)> leaveLobby;
        std::function<void()> createStats,createAchievements,createLeaderboards;
        std::function<void()> shutdownVoice;
        std::function<bool(GSMGameData&)> readGame;
        std::function<std::string()> language;
        std::function<void(const char*)> overlay,overlayWeb;
        std::function<void(const char*,Id)> overlayUser;
    };
    explicit SteamConnObject(Services);                                       // 0xaff2c0
    ~SteamConnObject();                                                       // 0xaffac0
    SteamConnObject(const SteamConnObject&)=delete;
    SteamConnObject& operator=(const SteamConnObject&)=delete;
    bool Connected() const { return mCallbacks.connected; }                     // 0xaffcf0
    int CurrentPlayers() const { return mCallbacks.currentPlayers; }
    bool HasDLC1() const { return mDLC1; }
    std::int64_t CreatedAt() const { return mCreatedAt; }
    FrontendPlayer Player() const;
    std::string PlayerName() const;
    std::string LocalIdText() const;                                          // 0xb03040
    bool Acknowledge() const;                                                 // 0xaffd00
    bool InGame() const;                                                      // 0xb02dc0
    void SetInviteReady(bool);                                                // 0xb03130, 0xb03170
    void Overlay(const char* name) const;                                     // 0xb03d20, 0xb03d40
    void Leaderboards() const;                                                // 0xb03d60
    void Chat() const;                                                        // 0xb03e40
    void ShowProfile(Id) const;                                               // 0xb03e80
    void OnConnected();                                                       // 0xaff7e0
    void OnDisconnected();                                                    // 0xaffa70
    void Close();                                                             // 0xb02c30
    static std::vector<std::string> TagKeys(const std::string&);              // 0xb032d0
    void ClearQuery();                                                        // 0xb03260
    void AddQuery(const std::string&);                                         // 0xb03510
    void StringFilter(std::string,std::string);                               // 0xb03730
    void NumericFilter(std::string,int,int);                                  // 0xb03810
    void NearFilter(std::string,int);                                         // 0xb038c0
    void BeginFind(GameFinder::Found,int kind,unsigned distance,
                   bool includePassword,bool dlc);                           // 0xb03960
    void StopFind();                                                          // 0xb03c40
    SteamCallbackQueue& Queue() { return mQueue; }
    SteamLobbyEvents& Events() { return mEvents; }
    SteamConnectionCallbacks& Callbacks() { return mCallbacks; }
    GameFinder& Games() { return mGames; }
    FriendFinder& Friends() { return mFriends; }
    InviteAccepter& Invites() { return mInvites; }
private:
    static void Warn(int,const char*);                                        // 0xaff2b0
    SteamConnectionMonitor::Services MonitorServices();
    InviteAccepter::Services InvitationServices();
    void Accept(Id sender,Id lobby);                                          // 0xb02290
    void LeaveLocal(unsigned prefix);
    void CompleteFind();                                                      // 0xb03ca0, 0xb03cb0
    Services mServices;
    mutable std::recursive_mutex mMutex;
    unsigned mState=0,mKind=0,mProgress=0;
    bool mRetainProgress=false;
    std::atomic<bool> mDLC1{false};
    std::int64_t mCreatedAt=0;
    GSMGameData mGame;
    std::set<Id> mKnown;
    SteamCallbackQueue mQueue;
    SteamLobbyEvents mEvents{mQueue};
    SteamConnectionCallbacks mCallbacks;
    InviteAccepter mInvites;
    Id mLobby=0;
    GSMGameData mPending;
    GameFinder mGames;
    FriendFinder mFriends;
    SteamConnectionMonitor mMonitor;
};
} // namespace Moho
