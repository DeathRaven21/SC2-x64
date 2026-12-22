#include "GameSessionManager.h"
#include "GSMConnection.h"
#include "GSMScoreServices.h"
#include "LuaCallObserver.h"
#include "LuaUtility.h"
#include "UserFrame.h"
#include "gpg/Log.h"
#include <utility>

namespace {
void CommitStats(lua_State* L,const Moho::ArmyScore& score) {
    if (!L) return;
    struct Restore {
        lua_State* state;
        int top;
        ~Restore() { lua_settop(state,top); }
    } restore{L,lua_gettop(L)};
    lua_createtable(L,0,int(score.size()));
    for (const auto& item:score) {
        lua_pushstring(L,item.first.c_str());
        lua_pushnumber(L,item.second);
        lua_rawset(L,-3);
    }
    auto script=Moho::LuaImport(L,"/lua/user/stats/statsLogic.lua");
    if (!script.Push() || !lua_istable(L,-1)) return;
    lua_pushliteral(L,"commitStats");
    lua_rawget(L,-2);
    lua_pushvalue(L,restore.top+1);
    Moho::LuaCallback(L,1,0,"commitStats");
}
}

void GameSessionManager::SyncPlayerStats(bool repeat,const Moho::GSMScoreServices& services) {
    std::lock_guard lock(mMutex);
    if (LocalPlayer().mUnknown2B || (!repeat && mReported)) return;
    if (!repeat) mReported=true;
    auto* world=services.world;
    if (!world) {
        gpg::LOG_Printf("Cant sync player stats because world session does not exist.");
        return;
    }
    auto scores=world->CopyArmyScores();
    const int index=mGame.mUnknownDD?0:LocalPlayer().mUnknown14;
    auto it=scores.find(index);
    if (it==scores.end()) {
        gpg::LOG_Printf("STATS: Cannot save stats or achievements because we could not find out army stats in the session army stats collection.");
        return;
    }
    // Lua receives the original counters before the report fills in missing
    // keys. Focus can change during the callback.
    CommitStats(services.userLua,it->second);
    auto* army=world->Player().Army(world->FocusArmy());
    if (!army) {
        gpg::LOG_Printf("FocusArmy is null in GameSessionManager::SyncPlayerStats");
        return;
    }
    Moho::GSMPlayerScore report(LocalPlayer(),*army,it->second);
    if (services.syncPlayer) services.syncPlayer(mGame,report);
}

bool GameSessionManager::EndMatch(const Moho::GSMScoreServices& services) {
    std::lock_guard lock(mMutex);
    if (mState==3) return false;
    SyncPlayerStats(false,services);
    MarkClosed();
    return true;
}

void GameSessionManager::SubmitPlayerScores(Moho::ArmyScoreTable scores,
                                            const Moho::GSMScoreServices& services) {
    std::lock_guard lock(mMutex);
    if (mScoresSubmitted) return;
    mScoresSubmitted=true;
    if (!services.world) return;

    Moho::GSMPlayerScores ordered;
    for (const auto& entry:mGame.mPlayers) {
        const auto& p=entry.second;
        if (!p.mUnknown2A || p.mUnknown2B) continue;
        const auto index=p.mUnknown14;
        const auto* army=services.world->Player().Army(unsigned(index));
        if (!army) {
            gpg::LOG_Printf("Army %d for %s not found in armies table. Cannot write stats",
                            index,p.mUnknown40.c_str());
            continue;
        }
        auto it=scores.find(index);
        if (it==scores.end() || !it->second.count("TotalScore")) {
            gpg::LOG_Printf("%s",p.mUnknown40.c_str());
            continue;
        }
        Moho::InsertScore(ordered,Moho::GSMPlayerScore(p,*army,it->second));
    }
    for (const auto& result:ordered) {
        const auto* p=FindPlayer(mGame,result.player);
        if (p && services.leaderboard && p->mUnknown10==LocalPlayer().mUnknown10)
            services.leaderboard(*p,mGame,result);
    }
}

namespace Moho {
void GSMConnection::SubmitScores(const ArmyScoreTable& table,const GSMScoreServices& host) {
    std::lock_guard lock(mMutex);
    if (auto* manager=mCurrent) {
        auto owner=manager->weak_from_this().lock();
        manager->SubmitPlayerScores(table,host);
    }
}

void GSMConnection::Victory(ArmyScoreTable table,const GSMScoreServices& host) {
    std::lock_guard lock(mMutex);
    auto* manager=mCurrent;
    if (!manager) return;
    auto owner=manager->weak_from_this().lock();
    {
        std::lock_guard guard(manager->mMutex);
        if (manager->mClosedOnce) return;
    }
    manager->EndMatch(host);
    if (mCurrent!=manager) return;
    manager->MarkClosedOnce();
    if (manager->IsParticipant()) manager->SubmitPlayerScores(std::move(table),host);
}

void GSMConnection::Eliminated(ArmyScoreTable table,const GSMScoreServices& host) {
    std::lock_guard lock(mMutex);
    if (auto* manager=mCurrent) {
        auto owner=manager->weak_from_this().lock();
        manager->EndMatch(host);
        if (mCurrent==manager && manager->IsParticipant())
            manager->SubmitPlayerScores(std::move(table),host);
    }
}

void GSMConnection::EndMatch(const GSMScoreServices& host) {
    std::lock_guard lock(mMutex);
    if (auto* manager=mCurrent) {
        auto owner=manager->weak_from_this().lock();
        manager->EndMatch(host);
    }
}

void GSMConnection::NotifyGameEnded() const {
    std::lock_guard lock(mMutex);
    if (auto* manager=mCurrent) {
        auto owner=manager->weak_from_this().lock();
        std::unique_lock guard(manager->mMutex);
        if (!manager->mClosedOnce) return;
        guard.unlock();
        manager->NotifyGameEnded();
    }
}
} // namespace Moho
