#include "SCGameSessionManager.h"
#include "GSMSessionDetail.h"
#include "RuleScript.h"
#include "ScenarioInfo.h"
#include "UserPrefs.h"
#include "gpg/Str.h"

namespace Moho {
namespace {
using namespace gsm::launch;

void LoadingFaction(CUserPrefs& prefs,const GSMPlayerData& local) {
    auto profile=prefs.Read("profile");
    if (LuaIsNil(profile)) return;
    auto profiles=LuaRawField(profile,"profiles");
    if (LuaIsNil(profiles)) return;
    auto selected=LuaRawIndex(profiles,prefs.ReadInt("profile.current",0));
    if (LuaIsNil(selected)) return;
    // The current entry gates this write to the enclosing profile table.
    auto* L=profile.State();
    RestoreStack stack{L};
    profile.Push();
    lua_pushliteral(L,"LoadingFaction");
    lua_pushinteger(L,int(local.mUnknown29)+1);
    lua_rawset(L,-3);
}

LuaObject SessionOptions(lua_State* L,const GSMGameData& game) {
    RestoreStack stack{L};
    auto options=SCGameSessionManager::DefaultOptions(L);
    options.Push();
    auto text=[&](const char* key,const std::string& s) {
        lua_pushstring(L,s.c_str());
        lua_setfield(L,-2,key);
    };
    auto number=[&](const char* key,int n) {
        lua_pushinteger(L,n);
        lua_setfield(L,-2,key);
    };
    text("Victory",game.mVictory);
    number("UnitCap",game.mUnitCap);
    text("PreBuiltUnits",game.mUnknown11C);
    text("NoRushOption",game.mUnknown138);
    text("FogOfWar",game.mUnknown100);
    text("TeamSpawn",game.mSpawn);
    LuaRawAssignBool(options,"AllowObservers",game.mUnknown154);
    number("Difficulty",game.mUnknown158);
    LuaRawAssignBool(options,"Ranked",game.mUnknown1A5);
    lua_newtable(L);
    int i=1;
    for (const auto& item:game.mOptions) {
        lua_pushstring(L,item.c_str());
        lua_rawseti(L,-2,i++);
    }
    lua_setfield(L,-2,"RestrictedCategories");
    return options;
}

void ExtraArmies(GSMGameData& game,const LuaObject& options,const LuaObject& scenario) {
    // PC tests the newly built options, after the optional session mod
    // callback. A CivilianAlliance on the scenario itself is ignored.
    auto alliance=LuaRawField(options,"CivilianAlliance");
    if (!alliance.Push()) return;
    auto* L=alliance.State();
    bool enabled=lua_isstring(L,-1) && _stricmp(lua_tostring(L,-1),"none");
    lua_pop(L,1);
    if (!enabled) return;
    auto extra=LuaGetByName(scenario,"Configurations.standard.customprops.ExtraArmies");
    auto names=AsText(extra);
    std::vector<std::string> tokens;
    gpg::STR_GetTokens(names.c_str()," ",&tokens);
    for (unsigned i=0;i<tokens.size();++i) {
        GSMPlayerData civilian;
        civilian.mUnknown40="civilian";
        civilian.mUnknown5C=tokens[i];
        civilian.mUnknown28=static_cast<unsigned char>(game.mPlayers.size());
        civilian.mUnknown2C=true;
        civilian.mUnknown10=i+66;
        game.mPlayers.emplace(civilian.mUnknown28,civilian);
    }
}
} // namespace

bool SCGameSessionManager::AssignArmies(const std::vector<std::string>& names,
                                         std::vector<GSMPlayerData*>& humans) {
    for (auto& entry:mGame.mPlayers) {
        auto& p=entry.second;
        if (p.mUnknown2A) InsertHuman(humans,humans.size(),&p);
        if (p.mUnknown2B) continue;
        if (p.mUnknown2A && !(mGame.mUnknown14&1)) {
            if (names.empty()) return false;
            p.mUnknown5C=names.front();
            p.mUnknown14=0;
            if (mArmies.empty()) InsertArmy(mArmies,0,{{p.mUnknown10},p.mUnknown5C,true});
            else mArmies.front().players.push_back(p.mUnknown10);
            continue;
        }
        if (p.mUnknown5C.empty() || p.mUnknown5C=="Uninitialized") {
            auto& start=p.mUnknown35;
            const unsigned limit=mGame.mUnknown80;
            // The original retries only values strictly above the limit.
            if (start>limit) {
                for (unsigned j=0;j<limit;++j) {
                    if (std::none_of(mGame.mPlayers.begin(),mGame.mPlayers.end(),
                                     [&](const auto& item){ return item.second.mUnknown35==j; })) {
                        start=static_cast<unsigned char>(j);
                        break;
                    }
                }
                if (start>limit) {
                    unsigned reason=0x200;
                    RemovePlayer(p,reason);
                    return false;
                }
            }
            if (start>=names.size()) return false;
            p.mUnknown5C=names[start];
        }
        p.mUnknown14=int(mArmies.size());
        InsertArmy(mArmies,mArmies.size(),{{p.mUnknown10},p.mUnknown5C,p.mUnknown2A});
    }
    return true;
}

void SCGameSessionManager::MutePlayers() const {
    if (!mHost.mute) return;
    for (auto& item:mGame.mPlayers) {
        auto& p=item.second;
        auto& local=LocalPlayer();
        if (p.mUnknown10==local.mUnknown10 && !p.mUnknown2A) continue;
        if (p.mUnknown2B && local.mUnknown2B) continue;
        if (p.mUnknown24!=-1 && p.mUnknown24==local.mUnknown24 && !p.mUnknown2B && !local.mUnknown2B)
            continue;
        mHost.mute(p.mUnknown10,true);
    }
}

void SCGameSessionManager::BindLaunch(Transport& transport) {
    transport.startMatch=[weak=weak_from_this()](GameSessionManager& manager) {
        auto self=weak.lock();
        if (self.get()!=&manager) return false;
        auto& sc=static_cast<SCGameSessionManager&>(manager);
        std::unique_lock lock(sc.mMutex);
        auto link=sc.mTransport;
        lock.unlock();
        return link && link->queue && sc.StartMatch(link->userLua,*link->queue);
    };
}

bool SCGameSessionManager::StartMatch(lua_State* L,SessionLaunchQueue& queue) {
    using namespace gsm::launch;
    std::unique_lock lock(mMutex);
    auto self=weak_from_this().lock();
    if (!self || !L) return false;
    auto scenario=ReadScenarioInfo(L,mGame.mUnknown64);
    if (LuaIsNil(scenario)) return false;
    if (mHost.preferences) LoadingFaction(*mHost.preferences,LocalPlayer());
    std::unique_ptr<SessionLaunch> launch;
    if (mGame.mUnknownDD) {
        auto setup=CampaignSetup(scenario,LocalPlayer().mUnknown40,mGame.mUnknown158);
        if (mHost.noNIS) mGame.mUnknown15C=true;
        auto options=LuaRawField(LuaRawField(setup,"scenarioInfo"),"Options");
        LuaRawAssignBool(options,"NoNIS",mGame.mUnknown15C);
        launch=CreateLocalSessionLaunch(setup);
    } else {
        launch=std::make_unique<SessionLaunch>();
        auto options=SessionOptions(L,mGame);
        LuaRawAssign(scenario,"Options",options);
        auto info=std::make_shared<LaunchInfoNew>();
        info->mScenarioMods=LuaEncode(EmptyOptions(L));
        if (mGame.mUnknown1B7) {
            auto query=LuaImportedField(L,"/lua/system/mods.lua","GetOfficialDLCModForSession");
            auto mods=CallForResult(query);
            if (!LuaIsNil(mods)) info->mScenarioMods=LuaEncode(mods);
        }
        info->mScenarioInfo=LuaEncode(scenario);
        info->mRandomSeed=mGame.mUnknownBC;
        info->mUnknown88=!mGame.mUnknownD1;
        info->mUnknown98=mGame.mUnknown1A5;
        std::vector<std::string> names;
        if (!GetArmyNames(scenario,names)) return false;
        unsigned char count=0;
        for (auto& entry:mGame.mPlayers) if (!entry.second.mUnknown2B) ++count;
        if (names.size()<count) return false;
        ExtraArmies(mGame,options,scenario);
        std::vector<GSMPlayerData*> humans;
        if (!AssignArmies(names,humans)) return false;
        std::vector<GSMPlayerData> remote;
        if (!BuildSources(L,mGame,LocalPlayer(),mArmies,humans,*launch,*info,remote,Variant::SC)) return false;
        auto link=mTransport?mTransport->connection:nullptr;
        if (!link) link=std::make_shared<GSMConnection>();
        launch->mClients=link->CreateClients(LocalPlayer(),mGame.mUnknownD8,mGame.mUnknownDC,remote);
        launch->mName=AsText(LuaRawField(scenario,"map"));
        launch->mInfo=std::move(info);
        launch->mLocalIndex=LocalPlayer().mUnknown30;
    }
    launch->mManager=std::move(self);
    MutePlayers();
    queue.Begin(std::move(launch));
    lock.unlock();
    Notify(Event(Event::MatchStarted));
    lock.lock();
    mState=2;
    return true;
}
} // namespace Moho
