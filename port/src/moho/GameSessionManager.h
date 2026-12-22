#pragma once
#include "GSMGameData.h"
#include "LuaBinder.h"
#include <functional>
#include <memory>
#include <mutex>

namespace Moho { struct SavedGameManager; }

// The settings and player records used by the session and saved-game paths.
// The manager owns the fallback player for a missing local index.
class GameSessionManager {
public:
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
    const GSMPlayerData* FindSlot(unsigned char slot) const;                   // 0xad4e60
    bool FirstOpenSlot(unsigned char& slot) const;                             // 0xad88e0
    unsigned char PlayerCount() const;                                         // 0xadc080
    unsigned char TeamCount() const;                                           // 0xadc0c0
    static bool PlayerChanged(const GSMPlayerData&,const GSMPlayerData&);      // 0xadc1b0
    const GSMPlayerData& LocalPlayer() const;                                  // 0xad81d0
    std::shared_ptr<GSMGameData> CopyGame() const;                             // 0xad8460
    Moho::SavedGameManager ForSave() const;

private:
    GSMGameData mGame;                                                         // +0x18
    unsigned mLocalIndex=~0u;                                                  // +0x1d0
    GSMPlayerData mFallback;                                                   // +0x1d4
    mutable std::recursive_mutex mMutex;                                       // +0x278
    bool mActive=false;                                                        // +0x298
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
