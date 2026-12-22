#include "GameFinder.h"
#include "GSMDataCopy.h"
#include "LobbyMetadata.h"
#include "gpg/Log.h"
#include <cstdlib>
#include <utility>

namespace Moho {
bool IsValidSteamId(std::uint64_t id) {
    const auto account=unsigned(id);
    const auto high=unsigned(id>>32);
    const auto kind=(high>>20)&15;
    const auto instance=high&0xfffff;
    const auto universe=high>>24;
    if (!kind || kind>=11 || !universe || universe>=6) return false;
    if (kind==1) return account && instance==1;
    if (kind==7) return account && !instance;
    return true;
}

void GameFinder::AddLobby(Id lobby) {
    const auto text=[&](const char* key) {
        return mProvider.data?mProvider.data(lobby,key):std::string{};
    };
    const auto number=[&](const char* key) { return std::atoi(text(key).c_str()); };
    auto ready=text("LobbyReady");
    if (ready.empty() || ready.front()!='1') {
        gpg::LOG_Printf("Unable to add lobby because the LobbyReady metadata has not been set");
        return;
    }
    GSMGameData game;
    game.mId=static_cast<long long>(lobby);
    game.mUnknown38=lobby;
    game.mUnknown84=text("name");
    ReadLobbyOptions(game,text);
    game.mUnknown1A5=number("Ranked")==1;
    game.mUnknown1A0=unsigned(number("GSMLobbyType"));
    game.mUnknown1A8=float(number("MinRanking"));
    game.mUnknown1AC=float(number("MaxRanking"));
    game.mUnknown1B0=float(number("AverageRanking"));
    game.mUnknown1B7=number("DLC1Enabled")==1;
    mGames.push_back(gsm::CopyGame(game));
    ++mListed;
    if (mFound) mFound(game);
}

void GameFinder::Replay() {
    std::lock_guard lock(mMutex);
    if (mFound) for (const auto& game:mGames) mFound(game);
}
void GameFinder::SetFound(Found found) {
    std::lock_guard lock(mMutex);
    mFound=std::move(found);
    Replay();
}
void GameFinder::SetDone(Done done) {
    std::lock_guard lock(mMutex);
    mDone=std::move(done);
}
bool GameFinder::Find(Id key,Id& out) const {
    std::lock_guard lock(mMutex);
    for (const auto& game:mGames) {
        if (Id(game.mId)==key) {
            out=Id(game.mId);
            return true;
        }
    }
    return false;
}
void GameFinder::DataUpdate(Id lobby,Id member) {
    if (lobby!=member) return;
    std::lock_guard lock(mMutex);
    if (mKnown.count(lobby)) AddLobby(lobby);
}
} // namespace Moho
