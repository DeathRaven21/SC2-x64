#include "GameSessionManager.h"
#include "GSMConnection.h"
#include "GSMDataCopy.h"
#include "gpg/Log.h"

void GameSessionManager::Publish() {
    std::unique_lock lock(mMutex);
    auto transport=mTransport;
    if (!transport || (!transport->publish && !transport->connection)) return;
    auto game=CopyGame();
    lock.unlock();
    if (transport->publish) transport->publish(*game);
    else transport->connection->Publish(*game);
}

bool GameSessionManager::SubmitPlayer(const GSMPlayerData& player,unsigned source) {
    std::unique_lock lock(mMutex);
    if (mActive) {
        if (source!=LocalPlayer().mUnknown10 && source!=player.mUnknown10) return false;
        return SetPlayerOptions(player);
    }
    auto transport=mTransport;
    lock.unlock();
    if (transport && transport->submitPlayer) transport->submitPlayer(player,source);
    else if (transport && transport->connection) transport->connection->SendPlayer(player,source);
    return true;
}

bool GameSessionManager::SubmitGame(const GSMGameData& game,unsigned source) {
    std::unique_lock lock(mMutex);
    if (mActive) {
        if (source!=LocalPlayer().mUnknown10) return false;
        return SetGameOptions(game);
    }
    auto transport=mTransport;
    lock.unlock();
    if (transport && transport->submitGame) transport->submitGame(game,source);
    else if (transport && transport->connection) transport->connection->SendGame(game,source);
    return true;
}

bool GameSessionManager::SetPlayerOptions(const GSMPlayerData& player) {
    std::unique_lock lock(mMutex);
    for (auto& entry:mGame.mPlayers) {
        if (entry.second.mUnknown10!=player.mUnknown10) continue;
        entry.second=player;
        Moho::gsm::RoundPlayer(entry.second);
        lock.unlock();
        Publish();
        return true;
    }
    gpg::LOG_Printf("Player %d not found in roster in GameSessionManager::SetPlayerOptions",
                    int(player.mUnknown10));
    return false;
}

bool GameSessionManager::SetGameOptions(const GSMGameData& game) {
    std::unique_lock lock(mMutex);
    if (!UpdateGame(game)) return false;
    lock.unlock();
    Publish();
    return true;
}
