#pragma once
#include "GameSessionManager.h"
#include "GSMLaunchOrder.h"
#include "LuaObject.h"
#include <cstdint>

namespace Moho {
struct DialogRequest;
class CUserPrefs;
struct SCGameSessionServices;
struct SCGameSessionHost {
    lua_State* lua=nullptr;
    std::function<std::int64_t()> ticks;
    std::function<void(const DialogRequest&)> dialog;
    std::function<void(bool)> toggleDialog;
    std::function<bool()> dialogVisible;
    std::function<unsigned()> random;
    CUserPrefs* preferences=nullptr;
    bool noNIS=false;                                                         // /nonis
    std::function<void(unsigned,bool)> mute;
    std::shared_ptr<SCGameSessionServices> services;
};

// PC game-specific overrides of the base GameSessionManager table at
// 0x13b4cbc. Instances keep shared ownership through the base manager.
class SCGameSessionManager : public ::GameSessionManager {
public:
    explicit SCGameSessionManager(SCGameSessionHost={});                      // 0xc94350
    static std::shared_ptr<SCGameSessionManager> Create(SCGameSessionHost={});  // 0xc942f0
    unsigned DefaultHook0C() const override { return 1; }                       // 0xc942e0

    static LuaObject DefaultOptions(lua_State*);                              // 0xc90ef0
    static LuaObject EmptyOptions(lua_State*);                                // 0xc90fc0
    static bool PlayerLess(const GSMPlayerData& a,const GSMPlayerData& b) {   // 0xc91020
        return gsm::LaunchPlayerLess(&a,&b);
    }

    void BeginCountdown();                                                     // 0xc91920
    void ShowLaunching();                                                      // 0xc91a20
    void CancelCountdown();                                                    // 0xc91b00
    using ::GameSessionManager::Launch;
    bool Launch() override;                                                     // 0xc91b30
    bool StartMatch(lua_State*,SessionLaunchQueue&) override;                   // 0xc91da0
    void BindLaunch(Transport&);
    virtual bool PrepareLocalHost(const GSMGameData&,const GSMPlayerData&);   // 0xc94680
    bool UpdateGame(const GSMGameData&) override;                            // 0xc94730
    bool PrepareJoin(const GSMGameData&,const GSMPlayerData&) override;      // 0xc947e0
    int DefaultAITeam() const override;                                      // 0xc94ac0
    bool AdmitPlayer(GSMPlayerData&,unsigned& reason) override;              // 0xc94c80
    bool Observe(const GSMPlayerData&,unsigned& reason) override;             // 0xc95f40
    void SessionUpdate(float seconds) override;                             // 0xc94890
    void PendingPlayer(unsigned) override;                                    // 0xc94d60
    void Payload(unsigned,const gpg::MemBuffer<const char>&) override;       // 0xc94f10
    void SubmitSummaryChat();                                                 // 0xcab970
    void Desync(int tick,std::vector<std::string> names) override;           // 0xc95020
    bool HandleRemoval(const GSMPlayerData&,unsigned& reason) override;       // 0xc95630
    void DisconnectDetected() override;                                       // 0xc95330
    void DisconnectCleared() override;                                        // 0xc95470
    void DisconnectDismissed() override;                                      // 0xc954a0
    void DisconnectQuit() override;                                           // 0xc954d0
    void DefaultHook6C() override;                                            // 0xc95550
    void SyncPlayerStats(bool repeat,const GSMScoreServices&) override;       // 0xc958d0
    bool DisconnectShown() const { return mDisconnectShown; }
    bool Dismissed() const { return mDisconnectDismissed; }
    void DefaultHook70(const GSMBet&) override;                              // 0xc95f00
    void DefaultHook74(const GSMBet&) override;                              // 0xc95f30
    float BetTime() const { return mBetTime; }
    bool RefreshMap() override;                                                 // 0xc91040
    static void CheckPlayerListSize(std::size_t);                            // 0xc966c0
    bool CanLaunch(std::string& reason) const override;                         // 0xc94480
    static void ShuffleStarts(std::vector<int>&,const std::function<unsigned()>&); // 0xc973a0
    float Countdown() const { return mCountdown; }
    bool Launching() const { return mLaunching; }
    std::int64_t LastTicks() const { return mLastTicks; }

private:
    void LaunchDialog() const;
    std::string Label(const char* table,const char* key) const;
    std::string DisconnectText() const;
    void DisconnectNotice(const std::string&) const;                         // 0xbe4ce0
    void SummaryDisconnect(const std::string&) const;                         // 0xcab670
    void AppendSummary(const std::string&) const;                             // 0xcab7e0
    void SummaryPayload(unsigned,const std::string&) const;                   // 0xcabb90
    void GamePayload(const std::string&) const;                               // 0xbc1b80
    void QuitDriver();
    void DesyncQuit();                                                        // 0xbe1fd0
    void ShowSummary();                                                       // 0xca7580
    void RequestExit();                                                       // 0xca7570
    void Waiting(const GSMBet&,unsigned local);                              // 0xc959a0
    void UpdateBet(const GSMBet&,unsigned local,float seconds);              // 0xc95ce0
    void AssignColor(GSMPlayerData&) const;                                  // 0xc94a00
    bool AssignArmies(const std::vector<std::string>&,std::vector<GSMPlayerData*>&);
    void MutePlayers() const;
    float mCountdown=0;                                                       // +0x2a0
    bool mLaunching=false;                                                    // +0x2a4
    float mBetTime=0;                                                        // +0x2a8
    bool mBetHidden=false;                                                   // +0x2ac
    bool mDisconnectShown=false,mDisconnectDismissed=false;                  // +0x2ad,+0x2ae
    std::int64_t mLastTicks=0;                                                // +0x2b0
    SCGameSessionHost mHost;
};
} // namespace Moho
