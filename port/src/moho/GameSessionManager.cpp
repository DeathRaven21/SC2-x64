#include "GameSessionManager.h"
#include "SavedGameFile.h"
#include "../gpg/FloatMath.h"
#include "AniLuaInternal.h"
#include <utility>

namespace {
void RoundPlayer(GSMPlayerData& value) {
    value.mUnknown0C=gpg::LoadX87(value.mUnknown0C);
    value.mUnknown38=gpg::LoadX87(value.mUnknown38);
}

void AssignGame(GSMGameData& target,const GSMGameData& source) {               // 0xad4790
    // The tree assignment avoids recopying its nodes on self-assignment.
    // The last three floats always pass through FLD/FSTP.
    if (&target!=&source) {
        target=source;
        for (auto& player:target.mPlayers) RoundPlayer(player.second);
    }
    target.mUnknown1A8=gpg::LoadX87(target.mUnknown1A8);
    target.mUnknown1AC=gpg::LoadX87(target.mUnknown1AC);
    target.mUnknown1B0=gpg::LoadX87(target.mUnknown1B0);
}
} // namespace

std::shared_ptr<GameSessionManager> GameSessionManager::Create() {
    return std::make_shared<GameSessionManager>();
}

std::shared_ptr<GameSessionManager> GameSessionManager::Create(const GSMGameData& game,unsigned index) {
    return std::make_shared<GameSessionManager>(game,index);
}

GameSessionManager::GameSessionManager(const GSMGameData& game,unsigned index)
    : mLocalIndex(index),mActive(true) {
    AssignGame(mGame,game);
}

void GameSessionManager::Host(const GSMGameData& game,GSMPlayerData& player) {
    std::lock_guard lock(mMutex);
    AssignGame(mGame,game);
    player.mUnknown2D=true;
    AssignGame(mGame,game);
    mGame.mPlayers.clear();
    auto it=mGame.mPlayers.emplace(player.mUnknown28,player);
    RoundPlayer(it->second);
    mGame.mUnknown25=1;
    mLocalIndex=player.mUnknown10;
    mActive=true;
}

bool GameSessionManager::ReadGame(GSMGameData& out) const {
    std::lock_guard lock(mMutex);
    AssignGame(out,mGame);
    return true;
}

bool GameSessionManager::Active() const {
    std::lock_guard lock(mMutex);
    return mActive;
}

bool GameSessionManager::IsCampaign() const {
    std::lock_guard lock(mMutex);
    return mGame.mUnknownDD;
}

const GSMPlayerData* GameSessionManager::FindPlayer(const GSMGameData& game,unsigned index) {
    for (const auto& entry:game.mPlayers)
        if (entry.second.mUnknown10==index) return &entry.second;
    return nullptr;
}

const GSMPlayerData* GameSessionManager::FindPlayer(unsigned index) const {
    std::lock_guard lock(mMutex);
    return FindPlayer(mGame,index);
}

const GSMPlayerData* GameSessionManager::FindPlayer(const GSMPlayerData& player) const {
    auto range=mGame.mPlayers.equal_range(player.mUnknown28);
    for (auto it=range.first;it!=range.second;++it)
        if (it->second.mUnknown10==player.mUnknown10) return &it->second;
    return nullptr;
}

const GSMPlayerData& GameSessionManager::LocalPlayer() const {
    std::lock_guard lock(mMutex);
    auto* local=FindPlayer(mGame,mLocalIndex);
    return local ? *local:mFallback;
}

std::shared_ptr<GSMGameData> GameSessionManager::CopyGame() const {
    std::shared_ptr<GSMGameData> copy(new GSMGameData);
    AssignGame(*copy,mGame);
    return copy;
}

Moho::SavedGameManager GameSessionManager::ForSave() const {
    auto game=CopyGame();
    auto index=LocalPlayer().mUnknown10;
    return {std::move(*game),index,true};
}

namespace Moho {
namespace {
int IsCampaign(lua_State* L) {                                                // 0xa8ea90
    auto& get=*static_cast<SessionCampaignBinding::Current*>(LuaBindingContext(L));
    auto* session=get ? get():nullptr;
    lua_pushboolean(L,session && session->IsCampaign());
    return 1;
}
const LuaBinding campaign{"SessionIsCampaign","Return true if the active session is a campaign session.",
                          ani_lua::Invoke<IsCampaign>};
} // namespace

SessionCampaignBinding::SessionCampaignBinding(LuaInitGroups& groups,Current current)
    : mCurrent(std::move(current)),mBinding(groups.user,campaign,"<global>",nullptr,&mCurrent) {}

} // namespace Moho
