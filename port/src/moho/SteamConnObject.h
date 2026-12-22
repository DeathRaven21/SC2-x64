#pragma once
#include "FriendFinder.h"
#include "InviteAccepter.h"
#include "SteamConnectionCallback.h"
#include "SteamConnectionMonitor.h"
#include <optional>
#include <utility>

class GameSessionManager;
namespace Moho {
class SteamPlayerStats;
class GSMConnection;
class GSMCallbacks;
struct GSMUpdateServices;
struct GSMHostServices;
struct GSMPlayerScore;
struct RankedRequest;
class SteamConnObject {
public:
    using Id=std::uint64_t;
    using Warning=void(*)(int,const char*);
    struct MatchNotice {                                                       // 0xafed30
        unsigned short minimum=0,maximum=0;
        std::string player;
        unsigned short rating=0;
        std::string otherPlayer;
        unsigned short otherRating=0;
        // The x86 provider selected one of two menu callbacks at search start.
        unsigned kind=0;
    };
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
        std::function<bool(Id,const char*,const char*)> setLobbyData;
        std::function<Id(Id)> joinLobby,lobbyOwner;
        std::function<void(Id)> connectLobby;
        std::function<void()> failJoin;
        std::function<GSMPlayerData()> localPlayer;
        std::function<void(const GSMPlayerData&)> startVoice;
        std::function<void()> requestLeaderboards;
        std::function<SteamPlayerStats*()> playerStats;
        std::function<void(GameSessionManager*,unsigned,const MatchNotice&)> match;
        std::function<Id(int,unsigned)> createLobby;
        std::function<GameSessionManager*(const GSMGameData&,const GSMPlayerData&)> createLobbyHost;
        std::function<void(bool,unsigned)> hostResult;
        std::function<void(const std::function<void(GameSessionManager*)>&)> withManager;
        std::weak_ptr<const GSMHostServices> host;
        std::function<bool(const GSMPlayerData&,const GSMGameData&)> joinGame;
        std::function<void(GameSessionManager*)> releaseManager;
        std::function<void()> releaseLobbyHost;
        std::function<void(const GSMPlayerScore&,unsigned)> rankedScore;
        std::function<void(int,bool)> requestExit;
        std::function<std::optional<unsigned>()> currentRounds;
        void BindConnection(std::weak_ptr<GSMConnection>);
    };
    struct LobbyState {
        unsigned state=0;
        Id id=0;
        unsigned rating=0;
        float range=0;
        int ladder=0;
        unsigned kind=0,progress=0;
        Id expected=0;
        unsigned char allowOther=0;
        unsigned rankedValue=0;                                               // +0x204
        unsigned faction=0,flag200=0;
        unsigned action=0;                                                   // +0x18
        float values208[4]{};
        bool flag218=false,flag219=false,flag21C=false;
        float elapsed=0;                                                     // +0x2c
        void WidenRange();
        void NarrowRange();
        void Offer(const Services&,SteamConnectionCallbacks&,const FrontendPlayer&,const GSMGameData&);
        void TryJoin(const Services&,const FrontendPlayer&,const GSMGameData&);
        void Select(std::list<GSMGameData>&,const std::set<Id>& rejected,GSMGameData&);
        bool Validate(const GSMPlayerData&);
        bool Remove(const Services&,const GSMPlayerData&);
        bool AcceptConnection(Id) const;
        static unsigned Rank(float);
        std::pair<unsigned,unsigned> Bounds() const;
        GSMPlayerData RankedPlayer(const Services&,const FrontendPlayer&,unsigned) const;
        void Create(const Services&,SteamConnectionCallbacks&,const GSMGameData&);
        void Created(const Services&,const FrontendPlayer&,const GSMGameData&,Id,unsigned);
        void Notify(const Services&,const FrontendPlayer&,GameSessionManager*,unsigned) const;
        bool Joined(const Services&,const FrontendPlayer&,GameSessionManager*);
        bool Launch(const Services&);
        void Publish(const Services&,const GSMGameData&) const;               // 0xb019b0
    };
    bool StartRanked(const GSMGameData&,const RankedRequest&);                // 0xb01360
    bool StartQuickMatch(const GSMGameData&,const RankedRequest&);            // 0xb01730
    void Update(float seconds);                                               // 0xb0b200
    void RunCallbacks() const;
    void StopRanked();                                                        // 0xb01670
    void StopQuickMatch();                                                    // 0xb01700
    GSMGameData PendingMatch() const;
    void WidenRange();
    void NarrowRange();
    void Publish(const GSMGameData&);
    LobbyState Snapshot() const;
    static void BindJoin(GSMUpdateServices&,std::weak_ptr<SteamConnObject>);
    bool JoinLobby(bool direct,unsigned char allowOther,Id expected,Id lobby);  // 0xaffd30
    bool LeaveLobby();                                                        // 0xb002a0
    bool Joined(GameSessionManager*);                                         // 0xb00380
    bool Begin(const GSMGameData&);                                          // 0xb02820
    bool Validate(const GSMPlayerData&);                                      // 0xb02910
    bool Remove(const GSMPlayerData&);                                        // 0xb02a70
    bool AcceptConnection(Id) const;                                          // 0xb03230
    bool LaunchGame();                                                         // 0xb004e0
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
    void Leave(unsigned prefix,Id);
    void Entered(Id,bool failed);                                             // 0xaffe60
    struct Driver;
    void StartSearch(const GSMGameData&,const RankedRequest&,bool ranked);
    void RecoverRanking(SteamPlayerStats&);
    void SelectMatch();
    void CompleteFind();                                                      // 0xb03ca0, 0xb03cb0
    Services mServices;
    mutable std::recursive_mutex mMutex;
    bool mRetainProgress=false;
    std::atomic<bool> mDLC1{false};
    std::int64_t mCreatedAt=0;
    GSMGameData mGame;
    std::set<Id> mKnown;
    SteamCallbackQueue mQueue;
    SteamLobbyEvents mEvents{mQueue};
    SteamConnectionCallbacks mCallbacks;
    InviteAccepter mInvites;
    LobbyState mLobby;
    GSMGameData mPending;
    GameFinder mGames;
    FriendFinder mFriends;
    SteamConnectionMonitor mMonitor;
};
} // namespace Moho
