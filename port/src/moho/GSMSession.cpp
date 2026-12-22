#include "GameSessionManager.h"
#include "GSMConnection.h"
#include "GSMOptions.h"
#include "GSMDataCopy.h"
#include "LocalSessionLaunch.h"
#include "LuaPath.h"
#include "LuaTable.h"
#include "LuaTransfer.h"
#include "LuaUtility.h"
#include "ScenarioInfo.h"
#include "ScenarioPath.h"
#include <algorithm>
#include <cstring>
extern "C" {
#include <lua.h>
}

namespace {
using namespace Moho;
struct RestoreStack {
    lua_State* L;
    int top=lua_gettop(L);
    ~RestoreStack() { lua_settop(L,top); }
};

std::string AsText(const LuaObject& value) {
    if (!value.Push()) return {};
    auto* L=value.State();
    auto* p=lua_tostring(L,-1);
    std::string result=p?p:"";
    lua_pop(L,1);
    return result;
}

LuaObject CampaignSetup(const LuaObject& scenario,const std::string& name) {   // 0xae0f90
    auto* L=scenario.State();
    RestoreStack stack{L};
    auto setup=LuaImportedField(L,"/lua/GameSessionManager.lua","SetupCampaignSession");
    if (!setup.Push() || !scenario.Push()) throw LuaRuntimeError("missing SetupCampaignSession");
    lua_pushstring(L,name.c_str());
    lua_pushinteger(L,1);
    for (int i=0;i<3;++i) lua_pushboolean(L,0);
    if (lua_pcall(L,6,1,0)) {
        const char* message=lua_tostring(L,-1);
        throw LuaRuntimeError(message?message:"SetupCampaignSession failed");
    }
    return LuaObject(L,-1);
}

std::string TeamInfo(lua_State* L,const GSMPlayerData& p) {
    RestoreStack stack{L};
    lua_newtable(L);
    auto text=[&](const char* key,const char* s) {
        lua_pushstring(L,s);
        lua_setfield(L,-2,key);
    };
    auto flag=[&](const char* key,bool b) {
        lua_pushboolean(L,b);
        lua_setfield(L,-2,key);
    };
    auto number=[&](const char* key,int v) {
        lua_pushinteger(L,v);
        lua_setfield(L,-2,key);
    };
    text("ArmyName",p.mUnknown5C.c_str());
    text("PlayerName",p.mUnknown40.c_str());
    flag("Civilian",false);
    flag("Human",p.mUnknown2A);
    text("AIPersonality","rush");
    number("ArmyColor",1);
    number("PlayerColor",1);
    number("Faction",int(p.mUnknown29)+1);
    return LuaEncode(LuaObject(L,-1));
}
} // namespace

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
    std::unique_lock lock(mMutex);
    auto self=weak_from_this().lock();
    if (!self || !L) return false;
    // The launch regenerates the path from the map ID. RefreshMap instead
    // reads the explicit resource name stored in the game settings.
    auto scenario=ReadScenarioInfo(L,ScenarioPath(mGame.mUnknown48));
    if (LuaIsNil(scenario)) return false;
    std::unique_ptr<SessionLaunch> launch;
    if (mGame.mUnknownDD) {
        auto setup=CampaignSetup(scenario,LocalPlayer().mUnknown40);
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
        auto teams=LuaGetByName(scenario,"Configurations.standard.teams");
        if (LuaIsNil(teams)) return false;
        for (LuaTableIterator team(teams);team;++team) {
            if (_stricmp(AsText(LuaRawField(team.Value(),"name")).c_str(),"FFA")) continue;
            for (LuaTableIterator army(LuaRawField(team.Value(),"armies"));army;++army)
                names.push_back(AsText(army.Value()));
            break;
        }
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
                    mArmies.push_back({{p.mUnknown10},p.mUnknown5C,p.mUnknown2A});
                else mArmies[index].players.push_back(p.mUnknown10);
            }
            if (p.mUnknown2A) humans.push_back(&p);
        }
        std::stable_sort(humans.begin(),humans.end(),[](const auto* a,const auto* b) {
            return a->mUnknown10<b->mUnknown10;                               // 0xad6bd0
        });

        info->mUnknown68=-1;
        launch->mFlag26=mGame.mUnknownD1;
        auto source=[&](GSMPlayerData& p,unsigned id) {
            p.mUnknown30=unsigned(info->mCommandSources.size());
            info->mCommandSources.push_back({p.mUnknown30,p.mUnknown40,id});
        };
        for (unsigned i=0;i<mArmies.size();++i) {
            const auto& army=mArmies[i];
            auto it=std::find_if(mGame.mPlayers.begin(),mGame.mPlayers.end(),[&](const auto& item) {
                return item.second.mUnknown10==army.players.front();
            });
            if (it==mGame.mPlayers.end()) return false;
            auto& first=it->second;
            auto& record=info->mArmies.emplace_back();
            if (army.human) {
                if (flags&4) {
                    info->mUnknown68=int(i);
                    for (auto& item:mGame.mPlayers) {
                        auto& p=item.second;
                        if (!p.mUnknown2A || p.mUnknown2B) continue;
                        source(p,unsigned(mGame.mUnknownD4));
                        record.mCommandSources.Add(p.mUnknown30);
                    }
                } else {
                    if (first.mUnknown10==LocalPlayer().mUnknown10) info->mUnknown68=int(i);
                    source(first,unsigned(mGame.mUnknownD4));
                    record.mCommandSources.Add(first.mUnknown30);
                }
            }
            info->mTeamInfo.push_back(TeamInfo(L,first));
        }
        std::vector<GSMPlayerData> remote;
        for (unsigned i=0;i<humans.size();++i) {
            auto& p=*humans[i];
            p.mUnknown18=int(i);
            if (p.mUnknown2B) source(p,launch->mFlag26?0u:~0u);
            if (p.mUnknown10!=LocalPlayer().mUnknown10) remote.push_back(p);
        }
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
