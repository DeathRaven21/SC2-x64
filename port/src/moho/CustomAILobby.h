#pragma once
#include "CustomAINames.h"
#include "CustomAIPlayer.h"
struct GSMPlayerData;

namespace Moho::UICustomAI {
// The frontend retains these services and the session. The add path may
// update the supplied player before the final settings submission.
struct Lobby {
    GameSessionManager* session=nullptr;
    PlayerNames names;
    RandomIndex random;
    ScriptReader reader;
    std::function<int(GameSessionManager&)> sessionValue;
    std::function<void(GameSessionManager&,unsigned char)> markSlot;
    std::function<bool(GameSessionManager&,GSMPlayerData&,unsigned&)> addPlayer;
    std::function<void(GameSessionManager&,const GSMPlayerData&,unsigned)> submitPlayer;
};
} // namespace Moho::UICustomAI