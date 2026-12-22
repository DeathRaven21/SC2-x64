#include "SteamConnObject.h"
#include "gpg/Str.h"
#include <utility>

namespace Moho {
std::vector<std::string> SteamConnObject::TagKeys(const std::string& input) {
    std::vector<std::string> result;
    const char* p=input.c_str();
    std::string token;
    while (gpg::STR_GetToken(&p,",",&token)) {
        result.push_back("tag_"+gpg::STR_Trim(token.c_str()));
    }
    return result;
}
void SteamConnObject::ClearQuery() { mGames.ClearFilters(); }
void SteamConnObject::StringFilter(std::string key,std::string value) {
    std::lock_guard lock(mMutex);
    mGames.StringFilter(std::move(key),std::move(value));
}
void SteamConnObject::NumericFilter(std::string key,int value,int comparison) {
    std::lock_guard lock(mMutex);
    mGames.NumericFilter(std::move(key),value,comparison);
}
void SteamConnObject::NearFilter(std::string key,int value) {
    std::lock_guard lock(mMutex);
    mGames.NearFilter(std::move(key),value);
}
void SteamConnObject::AddQuery(const std::string& query) {
    ClearQuery();
    if (query.empty()) return;
    auto terms=TagKeys(query);
    for (const auto& key:terms) NearFilter(key,1);
    StringFilter("TaggedGame","1");
    mGames.SetTerms(std::move(terms));
}
void SteamConnObject::BeginFind(GameFinder::Found found,int kind,unsigned distance,
                                bool includePassword,bool dlc) {
    {
        std::lock_guard lock(mMutex);
        if (!Connected()) return;
        mCallbacks.players.Set(mServices.numberOfPlayers?mServices.numberOfPlayers():0);
    }
    // Clearing may join an old worker whose completion takes the owner lock.
    if (kind==1) {
        mFriends.ClearResults();
        mFriends.SetFound(std::move(found));
        mFriends.Search();
        return;
    }
    mGames.ClearResults();
    mGames.SetFound(std::move(found));
    mGames.SetDone([this](bool) { CompleteFind(); });
    mGames.StringFilter("PrivateGame","0");
    mGames.StringFilter("GSMLobbyType","0");
    mGames.StringFilter("DLC1Enabled",dlc?"1":"0");
    if (!includePassword) mGames.StringFilter("HasPassword","0");
    mGames.Search(unsigned(kind),distance);
}
void SteamConnObject::StopFind() {
    if (mGames.Current()==GameFinder::Status::Running) mGames.Stop();
    mGames.SetFound({});
    mGames.SetDone({});
}
void SteamConnObject::CompleteFind() {
    const bool empty=mGames.Listed()==0;
    std::lock_guard lock(mMutex);
    if ((mLobby.kind==1 || mLobby.kind==2) && mLobby.progress==8) mLobby.progress=empty?11:9;
}
} // namespace Moho
