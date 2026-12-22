#pragma once
#include "GSMGameData.h"
#include <atomic>
#include <functional>
#include <mutex>
#include <vector>

namespace Moho {
// Result carried from the game-session callback to the matchmaking screen.
// The player list is distinct from the multimap inside the game data.
struct MatchmakingResult {
    using Players=std::vector<GSMPlayerData>;
    Players players;
    GSMGameData game;
    unsigned value=0;

    void AssignPlayers(const Players&);                                        // 0xc47360
};

struct MatchmakingInbox {
    std::atomic<bool> pending{false};
    MatchmakingResult result;
    mutable std::recursive_mutex mutex;

    void Publish(const GSMGameData&,unsigned,MatchmakingResult::Players);      // 0xc46800
    void Dismiss(const std::function<void(bool)>& setDialogVisible);           // 0xc46780
};
} // namespace Moho