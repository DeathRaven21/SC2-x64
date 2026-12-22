#include "GameSessionManager.h"
#include "GSMOptions.h"
#include "GSMSessionDetail.h"
#include "ScenarioInfo.h"
#include "ScenarioPath.h"

unsigned GameSessionManager::NextArmyPlayer(int index) {
    std::lock_guard lock(mMutex);
    if (index<0 || std::size_t(index)>=mArmies.size()) return 0;
    auto& group=mArmies[index];
    if (group.players.empty()) return 0;
    const auto result=group.players[group.next];
    if (++group.next==group.players.size()) group.next=0;
    return result;
}

bool GameSessionManager::StartMatch(lua_State* L,Moho::SessionLaunchQueue& queue) {
    using namespace Moho;
    using namespace Moho::gsm::launch;
    std::unique_lock lock(mMutex);
    auto self=weak_from_this().lock();
    if (!self || !L) return false;
    // The launch regenerates the path from the map ID. RefreshMap instead
    // reads the explicit resource name stored in the game settings.
    auto scenario=ReadScenarioInfo(L,ScenarioPath(mGame.mUnknown48));
    if (LuaIsNil(scenario)) return false;
    std::unique_ptr<SessionLaunch> launch;
    if (mGame.mUnknownDD) {
        auto setup=CampaignSetup(scenario,LocalPlayer().mUnknown40,1);
        launch=CreateLocalSessionLaunch(setup);
    } else {
        launch=std::make_unique<SessionLaunch>();
        auto options=gsm::DefaultOptions(L);
        LuaRawAssign(scenario,"Options",options);
        auto info=std::make_shared<LaunchInfoNew>();
        info->mScenarioMods=LuaEncode(gsm::EmptyOptions(L));
        info->mScenarioInfo=LuaEncode(scenario);
        info->mRandomSeed=mGame.mUnknownBC;
        info->mUnknown88=mGame.mUnknownD0;
        std::vector<std::string> names;
        if (!GetArmyNames(scenario,names)) return false;
        if (names.size()<mGame.mPlayers.size()) return false;
        const auto flags=mGame.mUnknown14;
        if (flags&2) {
            const auto used=(flags&4)?std::size_t(1):mGame.mPlayers.size();
            if (names.size()<used) return false;
            for (unsigned i=1;i<=names.size()-used;++i) {
                GSMPlayerData ai;
                ai.mUnknown40="AI_"+std::to_string(i);
                ai.mUnknown28=static_cast<unsigned char>(mGame.mPlayers.size());
                ai.mUnknown10=i+99;
                ai.mUnknown24=DefaultAITeam();
                mGame.mPlayers.emplace(ai.mUnknown28,ai);
            }
        }

        std::vector<GSMPlayerData*> humans;
        for (auto& item:mGame.mPlayers) {
            auto& p=item.second;
            if (!p.mUnknown2B) {
                const auto index=p.mUnknown2A && !(flags&1)?0:mArmies.size();
                if (index>=names.size()) return false;
                p.mUnknown5C=names[index];
                p.mUnknown14=int(index);
                if (index==mArmies.size())
                    InsertArmy(mArmies,mArmies.size(),{{p.mUnknown10},p.mUnknown5C,p.mUnknown2A});
                else mArmies[index].players.push_back(p.mUnknown10);
            }
            if (p.mUnknown2A) InsertHuman(humans,humans.size(),&p);
        }
        std::vector<GSMPlayerData> remote;
        if (!BuildSources(L,mGame,LocalPlayer(),mArmies,humans,*launch,*info,remote,Variant::Base)) return false;
        auto speed=AsText(LuaRawField(options,"GameSpeed"));
        mGame.mUnknownD8=!_stricmp(speed.c_str(),"fast")?4:1;
        mGame.mUnknownDC=!_stricmp(speed.c_str(),"adjustable");
        auto link=mTransport?mTransport->connection:nullptr;
        if (!link) link=std::make_shared<GSMConnection>();
        launch->mClients=link->CreateClients(LocalPlayer(),mGame.mUnknownD8,mGame.mUnknownDC,remote);
        launch->mName=AsText(LuaRawField(scenario,"map"));
        launch->mInfo=std::move(info);
        launch->mLocalIndex=LocalPlayer().mUnknown30;
    }
    launch->mManager=std::move(self);
    queue.Begin(std::move(launch));
    lock.unlock();
    Notify(Event(Event::MatchStarted));
    lock.lock();
    mState=2;
    return true;
}
