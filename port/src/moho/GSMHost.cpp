#include "GSMHost.h"
#include "GameSessionManager.h"
#include "GSMConnection.h"
#include "GSMDataCopy.h"
#include <utility>

namespace Moho {
float GetLobbyRating(const GSMGameData& game,GSMRatings* ratings) {
    if (!ratings || !ratings->loaded) return 1500.f;
    float& value=game.mUnknown1A5 ? ratings->alternate:ratings->primary;
    if (value<200.f) value+=1500.f;
    return value;
}
} // namespace Moho

bool GameSessionManager::BeginHost(const GSMGameData& game,GSMPlayerData& player) {
    std::unique_lock lock(mMutex);
    auto transport=mTransport;
    auto service=transport?transport->host:nullptr;
    player.mUnknown2D=!game.mUnknownD1;
    player.mUnknown0C=Moho::GetLobbyRating(game,service?service->ratings.get():nullptr);
    Moho::gsm::AssignGame(mGame,game);
    mGame.mUnknown10=!service || !service->flag2E0;
    mGame.mPlayers.clear();
    auto it=mGame.mPlayers.emplace(player.mUnknown28,player);
    Moho::gsm::RoundPlayer(it->second);
    mGame.mUnknown25=1;
    mLocalIndex=player.mUnknown10;
    mActive=true;
    RefreshMap();
    auto copy=CopyGame();
    lock.unlock();

    if (transport && transport->connection) transport->connection->Attach(this);
    if (service && service->start) {
        if (!service->start(*copy,true)) return false;
    } else if (transport && transport->connection && !transport->connection->Start(*copy,1)) {
        return false;
    }
    lock.lock();
    mState=1;
    return true;
}

bool GameSessionManager::PrepareHost(const GSMGameData& game,const GSMPlayerData& player) {
    std::lock_guard lock(mMutex);
    mLocalIndex=player.mUnknown10;
    Moho::gsm::AssignGame(mGame,game);
    mGame.mPlayers.clear();
    auto it=mGame.mPlayers.emplace(player.mUnknown28,player);
    auto& local=it->second;
    Moho::gsm::RoundPlayer(local);
    mGame.mUnknown25=1;
    local.mUnknown2D=true;
    auto service=mTransport?mTransport->host:nullptr;
    local.mUnknown0C=Moho::GetLobbyRating(game,service?service->ratings.get():nullptr);
    mState=1;
    mActive=true;
    RefreshMap();
    return true;
}

bool GameSessionManager::BeginJoin(const GSMGameData& game,const GSMPlayerData& player) {
    std::unique_lock lock(mMutex);
    Moho::gsm::AssignGame(mGame,game);
    mLocalIndex=~0u;
    mActive=false;
    RefreshMap();
    auto transport=mTransport;
    auto service=transport?transport->host:nullptr;
    lock.unlock();
    // The join request takes a copy of the caller's settings. RefreshMap
    // may already have changed the session's own start count.
    if (service && service->join) return service->join(player,game);
    return transport && transport->connection &&
           transport->connection->JoinGame(player,game,service.get());
}
