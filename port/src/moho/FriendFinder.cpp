#include "FriendFinder.h"
#include "GSMDataCopy.h"
#include "LobbyMetadata.h"
#include <utility>

namespace Moho {
FriendFinder::FriendFinder(Services provider)
    :AsyncThreadedNetworkCall(std::move(provider.worker)),mProvider(std::move(provider)) {}
FriendFinder::~FriendFinder() { Stop(); }
void FriendFinder::NameThread() { SetThreadName("FriendFinder"); }
unsigned FriendFinder::Listed() const { std::lock_guard lock(mMutex);return mListed; }
unsigned FriendFinder::Index() const { std::lock_guard lock(mMutex);return mIndex; }

void FriendFinder::StartRequest() {
    std::lock_guard lock(mMutex);
    Start();
}
void FriendFinder::Search() {
    if (Current()==Status::Running) Stop();
    std::lock_guard lock(mMutex);
    StartRequest();
}
void FriendFinder::ResetResults() {
    std::lock_guard lock(mMutex);
    mInitialized=false;
    mListed=mIndex=0;
    mKnown.clear();
    mGames.clear();
}
void FriendFinder::ClearResults() {
    if (Current()==Status::Running) Stop();
    std::lock_guard lock(mMutex);
    ResetResults();
}
void FriendFinder::Execute() {
    std::lock_guard lock(mMutex);
    mInterval=20;
    mInitialized=false;
}
void FriendFinder::Poll() {
    if (mProvider.runCallbacks) mProvider.runCallbacks();
    std::lock_guard lock(mMutex);
    constexpr unsigned immediateFriends=4;
    if (!mInitialized) {
        ResetResults();
        mCount=mProvider.friendCount?mProvider.friendCount(immediateFriends):0;
        mInitialized=true;
    }
    if (mIndex<mCount) {
        Session local,other;
        auto user=mProvider.localUser?mProvider.localUser():0;
        if (mProvider.gamePlayed) mProvider.gamePlayed(user,local);
        auto peer=mProvider.friendByIndex?mProvider.friendByIndex(mIndex,immediateFriends):0;
        if (mProvider.gamePlayed && mProvider.gamePlayed(peer,other) &&
            IsValidSteamId(other.lobby) && other.game==local.game) {
            mKnown.insert(other.lobby);
            if (mProvider.data && !mProvider.data(other.lobby,"name").empty()) {
                AddLobby(mProvider.persona?mProvider.persona(peer):std::string{},other.lobby);
                ++mIndex;
                mInterval=20;
            } else {
                // Do not advance this friend until the lobby name arrives.
                if (mProvider.requestData) mProvider.requestData(other.lobby);
                mInterval=500;
            }
        } else ++mIndex;
    }
    if (mIndex>=mCount) {
        mInterval=200;
        mStatus=Status::Complete;
    }
}
void FriendFinder::AddLobby(std::string name,Id lobby) {
    const auto text=[&](const char* key) {
        return mProvider.data?mProvider.data(lobby,key):std::string{};
    };
    auto ready=text("LobbyReady");
    if (ready.empty() || ready.front()!='1' || std::atoi(text("Ranked").c_str())==1) return;
    GSMGameData game;
    game.mId=static_cast<long long>(lobby);
    game.mUnknown38=lobby;
    game.mUnknown84=std::move(name);
    ReadLobbyOptions(game,text);
    game.mUnknown1B7=std::atoi(text("DLC1Enabled").c_str())==1;
    mGames.push_back(gsm::CopyGame(game));
    ++mListed;
    if (mFound) mFound(game);
}
void FriendFinder::Cancelled() {
    std::lock_guard lock(mMutex);
    mListed=mIndex=0;
    mGames.clear();
}
void FriendFinder::Replay() {
    std::lock_guard lock(mMutex);
    if (mFound) for (const auto& game:mGames) mFound(game);
}
void FriendFinder::SetFound(Found found) {
    std::lock_guard lock(mMutex);
    mFound=std::move(found);
    Replay();
}
bool FriendFinder::Find(Id key,Id& out) const {
    std::lock_guard lock(mMutex);
    for (const auto& game:mGames) {
        if (Id(game.mId)==key) {
            out=Id(game.mId);
            return true;
        }
    }
    return false;
}
} // namespace Moho
