#pragma once
#include "GSMConnection.h"
#include "GSMLaunchOrder.h"
#include "GSMLaunchVector.h"
#include "LocalSessionLaunch.h"
#include "LuaPath.h"
#include "LuaTable.h"
#include "LuaTransfer.h"
#include "LuaUtility.h"
#include <algorithm>
#include <cstring>
extern "C" {
#include <lua.h>
}

// Shared launch record construction for the base and PC game variants.
namespace Moho::gsm::launch {
struct RestoreStack {
    lua_State* L;
    int top=lua_gettop(L);
    ~RestoreStack() { lua_settop(L,top); }
};

inline std::string AsText(const LuaObject& value) {
    if (!value.Push()) return {};
    auto* L=value.State();
    auto* p=lua_tostring(L,-1);
    std::string result=p?p:"";
    lua_pop(L,1);
    return result;
}

// 0xae0f90 always passes difficulty 1. 0xc97010 uses the session value.
inline LuaObject CampaignSetup(const LuaObject& scenario,const std::string& name,int difficulty) {
    auto* L=scenario.State();
    RestoreStack stack{L};
    auto setup=LuaImportedField(L,"/lua/GameSessionManager.lua","SetupCampaignSession");
    if (!setup.Push() || !scenario.Push()) throw LuaRuntimeError("missing SetupCampaignSession");
    lua_pushstring(L,name.c_str());
    lua_pushinteger(L,difficulty);
    for (int i=0;i<3;++i) lua_pushboolean(L,0);
    if (lua_pcall(L,6,1,0)) {
        const char* message=lua_tostring(L,-1);
        throw LuaRuntimeError(message?message:"SetupCampaignSession failed");
    }
    return LuaObject(L,-1);
}

enum class Variant { Base, SC };
inline std::string TeamInfo(lua_State* L,const GSMPlayerData& p,Variant variant) {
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
    const bool sc=variant==Variant::SC;
    if (sc) for (auto& entry:p.mUnknown94) text(entry.first.c_str(),entry.second.c_str());
    text("ArmyName",p.mUnknown5C.c_str());
    text("PlayerName",p.mUnknown40.c_str());
    flag("Civilian",sc && p.mUnknown2C);
    flag("Human",p.mUnknown2A);
    text("AIPersonality",sc?p.mDifficulty.c_str():"rush");
    number("ArmyColor",sc?p.mUnknown1C:1);
    number("PlayerColor",sc?p.mUnknown20:1);
    number("Faction",int(p.mUnknown29)+1);
    if (sc) number("Team",int(unsigned(p.mUnknown24)+1u));
    return LuaEncode(LuaObject(L,-1));
}

inline bool GetArmyNames(const LuaObject& scenario,std::vector<std::string>& names) {
    auto teams=LuaGetByName(scenario,"Configurations.standard.teams");
    if (LuaIsNil(teams)) return false;
    for (LuaTableIterator team(teams);team;++team) {
        if (_stricmp(AsText(LuaRawField(team.Value(),"name")).c_str(),"FFA")) continue;
        for (LuaTableIterator army(LuaRawField(team.Value(),"armies"));army;++army)
            InsertName(names,names.size(),AsText(army.Value()));
        break;
    }
    return true;
}

// groups is the manager's private army list. Human observers get a
// command source in sorted player order after all participating armies.
template<class Groups>
bool BuildSources(lua_State* L,GSMGameData& game,const GSMPlayerData& local,const Groups& groups,
                  std::vector<GSMPlayerData*>& humans,SessionLaunch& launch,LaunchInfoNew& info,
                  std::vector<GSMPlayerData>& remote,Variant variant) {
    const auto flags=game.mUnknown14;
    gsm::SortLaunchPlayers(humans,int(humans.size()));      // 0xada962, 0xc9389a

    info.mUnknown68=-1;
    launch.mFlag26=game.mUnknownD1;
    auto source=[&](GSMPlayerData& p,unsigned id) {
        p.mUnknown30=unsigned(info.mCommandSources.size());
        info.mCommandSources.push_back({p.mUnknown30,p.mUnknown40,id});
    };
    for (unsigned i=0;i<groups.size();++i) {
        const auto& army=groups[i];
        auto it=std::find_if(game.mPlayers.begin(),game.mPlayers.end(),[&](const auto& item) {
            return item.second.mUnknown10==army.players.front();
        });
        if (it==game.mPlayers.end()) return false;
        auto& first=it->second;
        auto& record=info.mArmies.emplace_back();
        if (army.human) {
            if (flags&4) {
                info.mUnknown68=int(i);
                for (auto& item:game.mPlayers) {
                    auto& p=item.second;
                    if (!p.mUnknown2A || p.mUnknown2B) continue;
                    source(p,unsigned(game.mUnknownD4));
                    record.mCommandSources.Add(p.mUnknown30);
                }
            } else {
                if (first.mUnknown10==local.mUnknown10) info.mUnknown68=int(i);
                source(first,unsigned(game.mUnknownD4));
                record.mCommandSources.Add(first.mUnknown30);
            }
        }
        info.mTeamInfo.push_back(TeamInfo(L,first,variant));
        if (variant==Variant::SC && !first.mUnknown36) info.mUnknown98=false;
    }
    for (unsigned i=0;i<humans.size();++i) {
        auto& p=*humans[i];
        p.mUnknown18=int(i);
        if (p.mUnknown2B) source(p,launch.mFlag26?0u:~0u);
        if (p.mUnknown10!=local.mUnknown10) InsertRemote(remote,remote.size(),p);
    }
    return true;
}
} // namespace Moho::gsm::launch
