#pragma once
#include "GameSessionManager.h"
#include "GSMLaunchOrder.h"
#include "LuaObject.h"
#include <cstdint>

namespace Moho {
struct DialogRequest;
class CUserPrefs;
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
    bool RefreshMap() override;                                                 // 0xc91040
    static void CheckPlayerListSize(std::size_t);                            // 0xc966c0
    bool CanLaunch(std::string& reason) const override;                         // 0xc94480
    static void ShuffleStarts(std::vector<int>&,const std::function<unsigned()>&); // 0xc973a0
    float Countdown() const { return mCountdown; }
    bool Launching() const { return mLaunching; }
    std::int64_t LastTicks() const { return mLastTicks; }

private:
    void LaunchDialog() const;
    bool AssignArmies(const std::vector<std::string>&,std::vector<GSMPlayerData*>&);
    void MutePlayers() const;
    float mCountdown=0;                                                       // +0x2a0
    bool mLaunching=false;                                                    // +0x2a4
    [[maybe_unused]] float mUnknown2A8=0;
    [[maybe_unused]] bool mUnknown2AC=false,mUnknown2AD=false,mUnknown2AE=false;
    std::int64_t mLastTicks=0;                                                // +0x2b0
    SCGameSessionHost mHost;
};
} // namespace Moho
