#pragma once
#include "GSMGameData.h"
#include "LuaBinder.h"
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

namespace Moho { struct SavedGameManager; }

// The settings and player records used by the session and saved-game paths.
// The manager owns the fallback player for a missing local index.
class GameSessionManager {
public:
    // The executable stores a list of callbacks for each integer event.
    // Value and player carry the arguments used by the individual dispatchers.
    struct Event {
        enum Kind : int {
            HostResult=0,JoinResult=1,PlayerAdded=2,PlayerUpdated=3,PlayerRemoved=4,
            State5=5,State6=6,GameChanged=7,Chat=8,Launch=10,PlayerNotice=11,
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
    void NotifyGameEnded() const;                                              // 0xad7fe0
    void NotifyJoin(bool success,unsigned reason,const GSMGameData&,
                    const GSMPlayerData&);                                    // 0xad8d50
    void NotifyState5();                                                      // 0xadb7e0
    void NotifyState6();                                                      // 0xadb940
    bool NotifyRemoved(const GSMPlayerData&,unsigned reason) const;            // 0xadba60
    bool NotifyHost(bool success,unsigned reason) const;                       // 0xadbb10
    bool NotifyPlayer(unsigned id) const;                                      // 0xadbfe0
    int SessionState() const;

    static std::shared_ptr<GameSessionManager> Create();                       // 0xad53c0
    static std::shared_ptr<GameSessionManager> Create(const GSMGameData&,unsigned); // 0xad5420
    GameSessionManager()=default;                                              // 0xad4ac0
    GameSessionManager(const GSMGameData&,unsigned);                           // 0xad4660
    void Host(const GSMGameData&,GSMPlayerData&);                              // 0xad54a0
    bool ReadGame(GSMGameData&) const;                                         // 0xad82d0
    bool Active() const;                                                       // 0xad8350
    bool IsCampaign() const;                                                   // 0xad8390
    // These pointers and references are borrowed until game data changes.
    static const GSMPlayerData* FindPlayer(const GSMGameData&,unsigned);       // 0xad4d40
    const GSMPlayerData* FindPlayer(unsigned) const;                           // 0xad4d80
    const GSMPlayerData* FindPlayer(const GSMPlayerData&) const;               // 0xad4ca0
    bool RefreshMap();                                                        // 0xad95e0
    bool UpdateGame(const GSMGameData&);                                      // 0xadbbd0
    // Synchronous calls across the boundary between the lobby and its
    // transport. Data arguments are borrowed for the duration of the call.
    struct Transport {
        std::function<void(const GSMGameData&)> publish;
        std::function<void(const GSMPlayerData&,unsigned)> remove;
        std::function<void(const GSMPlayerData&,unsigned)> submitPlayer;
        std::function<void(const GSMGameData&,unsigned)> submitGame;
        std::function<void(const GSMPlayerData&)> trimPlayers;
    };
    void SetTransport(std::shared_ptr<const Transport>);
    bool SubmitPlayer(const GSMPlayerData&,unsigned source);                  // 0xad65f0
    bool SubmitGame(const GSMGameData&,unsigned source);                      // 0xad6760
    bool SetPlayerOptions(const GSMPlayerData&);                              // 0xad9140
    bool SetGameOptions(const GSMGameData&);                                  // 0xad9230
    bool PrepareJoin(const GSMGameData&,const GSMPlayerData&);                // 0xad5d30
    bool AssignSlot(GSMPlayerData&,unsigned& reason);                         // 0xad8a30
    bool AdmitPlayer(GSMPlayerData&,unsigned& reason);                        // 0xad8610
    const GSMPlayerData* FindSlot(unsigned char slot) const;                   // 0xad4e60
    bool FirstOpenSlot(unsigned char& slot) const;                             // 0xad88e0
    unsigned char PlayerCount() const;                                         // 0xadc080
    unsigned char TeamCount() const;                                           // 0xadc0c0
    static bool PlayerChanged(const GSMPlayerData&,const GSMPlayerData&);      // 0xadc1b0
    const GSMPlayerData& LocalPlayer() const;                                  // 0xad81d0
    std::shared_ptr<GSMGameData> CopyGame() const;                             // 0xad8460
    Moho::SavedGameManager ForSave() const;

private:
    void Publish();
    GSMGameData mGame;                                                         // +0x18
    unsigned mLocalIndex=~0u;                                                  // +0x1d0
    GSMPlayerData mFallback;                                                   // +0x1d4
    mutable std::recursive_mutex mMutex;                                       // +0x278
    bool mActive=false;                                                        // +0x298
    int mState=0;                                                              // +0x29c
    std::map<int,ListenerList> mListeners;                                     // +0x08
    std::shared_ptr<const Transport> mTransport;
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
