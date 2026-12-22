#pragma once
#include "GSMPlayerScore.h"
#include <functional>

struct lua_State;
struct GSMPlayerData;
struct GSMGameData;

namespace Moho {
class UserFrameReceiver;
struct GSMScoreServices {
    // Borrowed for the lifetime of a world. The host can omit either
    // provider function when no matching service is active.
    const UserFrameReceiver* world=nullptr;
    lua_State* userLua=nullptr;
    std::function<void(const GSMGameData&,const GSMPlayerScore&)> syncPlayer;
    std::function<void(const GSMPlayerData&,const GSMGameData&,const GSMPlayerScore&)> leaderboard;
};
} // namespace Moho
