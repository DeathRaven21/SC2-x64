#pragma once
#include "GSMGameData.h"
#include "GSMBet.h"
#include "ArmyScore.h"
#include "LuaBinder.h"
#include "gpg/MemBuffer.h"
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace Moho {
struct SavedGameManager;
class GSMConnection;
class SCGameSessionManager;
class IClientManager;
struct GSMHostServices;
struct GSMScoreServices;
class SessionLaunchQueue;
}

// The settings and player records used by the session and saved-game paths.
// The manager owns the fallback player for a missing local index.
class GameSessionManager : public std::enable_shared_from_this<GameSessionManager> {
public:
    // The executable stores a list of callbacks for each integer event.
    // Value and player carry the arguments used by the individual dispatchers.
    struct Event {
        enum Kind : int {
            HostResult=0,JoinResult=1,PlayerAdded=2,PlayerUpdated=3,PlayerRemoved=4,
            State5=5,State6=6,GameChanged=7,Chat=8,MatchStarted=9,Launch=10,PlayerNotice=11,
            CheckPlayer=12,GameEnded=13
        };
        int kind;
        const GSMPlayerData* player=nullptr;                                  // borrowed for this call
        unsigned value=0;
        bool success=false;
        struct Admission { GSMPlayerData& candidate;unsigned& reason; };
        Admission* admission=nullptr;                                         // only during CheckPlayer
        std::string text;
        explicit Event(int type) : kind(type) {}
    };
    using Listener=std::function<bool(const Event&)>;
    using ListenerList=std::vector<std::shared_ptr<const Listener>>;
    bool AddListener(int kind,Listener);                                       // 0xad4eb0
    bool CheckListener(int kind,const Listener&) const;                         // 0xad5090
    ListenerList Listeners(int kind) const;                                   // 0xad5170
    bool Notify(const Event&) const;
    bool SendChat(unsigned char channel,const char* text,
                  const std::function<Moho::IClientManager*()>& clients={});   // 0xad8420
    void NotifyChat(const GSMPlayerData&,unsigned channel,const char* text) const; // 0xadb660
    void NotifyGameEnded() const;                                              // 0xad7fe0
    void NotifyJoin(bool success,unsigned reason,const GSMGameData&,
                    const GSMPlayerData&);                                    // 0xad8d50
    bool NotifyRemoved(const GSMPlayerData&,unsigned reason) const;            // 0xadba60
    bool NotifyHost(bool success,unsigned reason) const;                       // 0xadbb10
    bool NotifyPlayer(unsigned id) const;                                      // 0xadbfe0
    int SessionState() const;

    static std::shared_ptr<GameSessionManager> Create();                       // 0xad53c0
    static std::shared_ptr<GameSessionManager> Create(const GSMGameData&,unsigned); // 0xad5420
    GameSessionManager()=default;                                              // 0xad4ac0
    GameSessionManager(const GSMGameData&,unsigned);                           // 0xad4660

    // Virtual dispatch shared by the base session and the PC game subclass.
    // Comments refer to the 32-bit table at 0x13a1984. Native objects use
    // their compiler's own virtual method layout.
    virtual bool StartMatch(lua_State*,Moho::SessionLaunchQueue&);              // +0x00 0xad9bc0
    virtual bool RefreshMap();                                                  // +0x04 0xad95e0
    virtual ~GameSessionManager();                                              // +0x08 0xad4b90, 0xad4740
    virtual unsigned DefaultHook0C() const { return 0; }                        // +0x0c 0xad5490
    virtual bool Observe(const GSMPlayerData&,unsigned&) { return true; }       // +0x10 0xad69b0
    virtual bool CanLaunch(std::string& reason) const;                          // +0x14 0xad6bf0
    virtual bool Launch(bool force);                                            // +0x18 0xad6c60
    virtual bool Launch();                                                      // +0x1c 0xad6c50
    virtual void FillAIPlayers();                                               // +0x20 0xad92f0
    virtual bool FirstOpenSlot(unsigned char& slot) const;                      // +0x24 0xad88e0
    virtual bool AssignSlot(GSMPlayerData&,unsigned& reason);                   // +0x28 0xad8a30
    virtual bool AdmitPlayer(GSMPlayerData&,unsigned& reason);                  // +0x2c 0xad8610
    virtual void SessionUpdate(float) {}                                        // +0x30 0xad5ba0
    virtual bool PrepareJoin(const GSMGameData&,const GSMPlayerData&);          // +0x34 0xad5d30
    virtual bool PrepareHost(const GSMGameData&,const GSMPlayerData&);          // +0x38 0xad5bb0
    virtual bool UpdateGame(const GSMGameData&);                                // +0x3c 0xadbbd0
    virtual void PendingPlayer(unsigned) {}                                     // +0x40 0xadbfc0
    virtual void Payload(unsigned,const gpg::MemBuffer<const char>&) {}         // +0x44 0xadbfd0
    virtual void Desync(int,std::vector<std::string>) {}                        // +0x48 0xadc2d0
    virtual void MarkClosed();                                                  // +0x4c 0xad72d0
    virtual void NotifyState5();                                                // +0x50 0xadb7e0
    virtual void NotifyState6();                                                // +0x54 0xadb940
    virtual void DisconnectDetected();                                          // +0x58 0xadb900
    virtual void DisconnectCleared();                                           // +0x5c 0xadb910
    virtual void DisconnectDismissed();                                         // +0x60 0xadb920
    virtual void DisconnectQuit();                                              // +0x64 0xadb930
    virtual bool HandleRemoval(const GSMPlayerData&,unsigned& reason);          // +0x68 0xadb3b0
    virtual void DefaultHook6C() {}                                             // +0x6c 0xadb3a0
    virtual void DefaultHook70(const Moho::GSMBet&) {}                          // +0x70 0xad69c0
    virtual void DefaultHook74(const Moho::GSMBet&) {}                          // +0x74 0xad69d0
    virtual int DefaultAITeam() const { return -1; }                            // +0x78 0xadb390
    virtual void SyncPlayerStats(bool repeat,const Moho::GSMScoreServices&);    // +0x7c 0xad6e40

    unsigned NextArmyPlayer(int index);                                       // 0xad8520
    bool EndMatch(const Moho::GSMScoreServices&);                           // 0xad72f0
    void SubmitPlayerScores(Moho::ArmyScoreTable,const Moho::GSMScoreServices&); // 0xad7470
    bool MarkClosedOnce();                                                    // 0xad8070
    bool Disconnect();                                                        // 0xad6d80
    void ReceiveText(std::string) const;                                      // 0xadc260
    bool IsParticipant() const;                                               // 0xad73c0
    void Host(const GSMGameData&,GSMPlayerData&);                              // 0xad54a0
    bool StartHostedGame(unsigned flags);                                    // 0xad5610
    bool BeginHost(const GSMGameData&,GSMPlayerData&);                         // 0xad56d0
    bool BeginJoin(const GSMGameData&,const GSMPlayerData&);                  // 0xad5ad0
    bool ReadGame(GSMGameData&) const;                                         // 0xad82d0
    bool Active() const;                                                       // 0xad8350
    bool IsCampaign() const;                                                   // 0xad8390
    // These pointers and references are borrowed until game data changes.
    static const GSMPlayerData* FindPlayer(const GSMGameData&,unsigned);       // 0xad4d40
    const GSMPlayerData* FindPlayer(unsigned) const;                           // 0xad4d80
    const GSMPlayerData* FindPlayer(const GSMPlayerData&) const;               // 0xad4ca0
    // Synchronous calls across the boundary between the lobby and its
    // transport. Data arguments are borrowed for the duration of the call.
    struct Transport {
        std::function<void(const GSMGameData&)> publish;
        std::function<void(const GSMPlayerData&,unsigned)> remove;
        std::function<void(const GSMPlayerData&,unsigned)> submitPlayer;
        std::function<void(const GSMGameData&,unsigned)> submitGame;
        std::function<void(const GSMPlayerData&)> trimPlayers;
        std::shared_ptr<Moho::GSMConnection> connection;
        std::shared_ptr<Moho::GSMHostServices> host;
        std::function<bool(GameSessionManager&)> startMatch;
        // Borrowed from the active user session during the launch.
        lua_State* userLua=nullptr;
        Moho::SessionLaunchQueue* queue=nullptr;
    };
    void SetTransport(std::shared_ptr<const Transport>);
    bool SubmitPlayer(const GSMPlayerData&,unsigned source);                  // 0xad65f0
    bool SubmitGame(const GSMGameData&,unsigned source);                      // 0xad6760
    bool SetPlayerOptions(const GSMPlayerData&);                              // 0xad9140
    bool SetGameOptions(const GSMGameData&);                                  // 0xad9230
    bool InsertPlayer(GSMPlayerData&,unsigned& reason);                       // 0xad5dd0
    bool RemovePlayer(const GSMPlayerData&,unsigned& reason);                 // 0xad58b0
    bool ReadSlot(unsigned char,GSMPlayerData&) const;                        // 0xad8100
    bool SetSlotBit(unsigned char);                                           // 0xad6010
    bool UpdateSlotMask(unsigned char,unsigned& reason);                      // 0xad6150
    bool TrimPlayers();                                                       // 0xad63a0
    bool RequestMove(unsigned char slot,unsigned& reason);                    // 0xad64c0
    bool RequestMove(const GSMPlayerData&,unsigned char slot,unsigned& reason); // 0xad8e70
    bool MovePlayer(const GSMPlayerData&,unsigned char slot);                  // 0xad8fc0
    bool RequestObserve(unsigned& reason);                                    // 0xad68c0
    bool RequestTrim();                                                       // 0xad6280
    const GSMPlayerData* FindSlot(unsigned char slot) const;                   // 0xad4e60
    unsigned char PlayerCount() const;                                         // 0xadc080
    unsigned char TeamCount() const;                                           // 0xadc0c0
    static bool PlayerChanged(const GSMPlayerData&,const GSMPlayerData&);      // 0xadc1b0
    const GSMPlayerData& LocalPlayer() const;                                  // 0xad81d0
    std::shared_ptr<GSMGameData> CopyGame() const;                             // 0xad8460
    Moho::SavedGameManager ForSave() const;

    // A launch group owns its player IDs. The manager retains the
    // current group list and its rotating player cursors privately.
    struct ArmyGroup {
        std::vector<unsigned> players;
        std::string name;
        bool human;
        unsigned next=0;
    };

private:
    friend class Moho::GSMConnection;
    friend class Moho::SCGameSessionManager;
    unsigned char FirstOpenStart() const;
    void Publish();
    GSMGameData mGame;                                                         // +0x18
    unsigned mLocalIndex=~0u;                                                  // +0x1d0
    GSMPlayerData mFallback;                                                   // +0x1d4
    mutable std::recursive_mutex mMutex;                                       // +0x278
    bool mActive=false;                                                        // +0x298
    bool mClosedOnce=false;                                                   // +0x299
    bool mReported=false;                                                     // +0x29a
    bool mScoresSubmitted=false;                                             // +0x29b
    int mState=0;                                                              // +0x29c
    std::map<int,ListenerList> mListeners;                                     // +0x08
    std::shared_ptr<const Transport> mTransport;
    std::vector<ArmyGroup> mArmies;                                           // +0x288
};

namespace Moho {
class SessionCampaignBinding {
public:
    using Current=std::function<const GameSessionManager*()>;
    SessionCampaignBinding(LuaInitGroups&,Current);
private:
    Current mCurrent;
    CScrLuaBinder mBinding;
};
} // namespace Moho
