#include "SimBoot.h"
#include "DoScript.h"
#include "GameRulesImpl.h"
#include "LaunchInfo.h"
#include "LuaBinder.h"
#include "LuaTask.h"
#include "NavigationManager.h"
#include "PhysicsCommands.h"
#include "ScriptState.h"
#include "SimDataBindings.h"
#include "SimLog.h"
#include "SimulationControl.h"
#include "SimulationMap.h"
#include <sstream>
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
char simKey;

void RunInit(lua_State* L,const SimInit& host,const char* path) {
    try {
        if (host.script) host.script(L,path);
        else DoScript(L,path);
    } catch (const LuaRuntimeError&) {
        // Each of the two initialization scripts has a separate handler.
        // 0x8742e8 and 0x874340 resume construction after a script error.
    }
}
} // namespace

std::string SIM_LogName(const std::string& directory,unsigned beat) {         // 0x873930
    char file[32];
    std::snprintf(file,sizeof file,"beat%05d.log",int(beat));
    return directory+file;
}

SimBoot* SIM_OwnerFromLua(lua_State* L) {
    if (!L) return nullptr;
    lua_pushlightuserdata(L,&simKey);
    lua_rawget(L,LUA_REGISTRYINDEX);
    auto* owner=static_cast<SimBoot*>(lua_touserdata(L,-1));
    lua_pop(L,1);
    return owner;
}

Sim* SIM_FromLua(lua_State* L) {
    auto* owner=SIM_OwnerFromLua(L);
    return owner ? &owner->State():nullptr;
}

void SimBoot::InitializeMap(LaunchInfoBase& launch,RRuleGameRulesImpl& rules,
                            const SimInit& host) {                           // 0x873a30
    auto& s=mSim;
    if (s.mLua || s.mMap || mScript || !mArmies.empty())
        throw std::logic_error("simulation map already initialized");
    if (!launch.mMap || !host.mapName)
        throw std::invalid_argument("simulation requires terrain and map name");
    s.mBeatComplete=true;
    s.mRules=&rules;
    auto& ctl=SIM_Control(s);
    ctl.traceEnabled=true;
    ctl.rounds=1;
    for (const auto& player:launch.mCommandSources) {                         // 0x87ff50
        s.mConsole.mNames.push_back(player.mName);
        ctl.players.push_back({player.mIndex,int(player.mId)});               // +0x20 pause budget
    }
    if (host.syncLog && !host.log) SIM_OpenLog(s,*host.syncLog);
    else s.mLogFile=host.log;
    mNavDesync=host.navDesync;
    SIM_Log(s,"********** beat %d **********\n",int(s.mBeat));
    mMap=std::move(launch.mMap);
    mMapName=host.mapName;
    mFiles=host.files;
    s.mMap=mMap.get();
    s.mFocusArmy=s.mPreviousFocusArmy=unsigned(launch.mUnknown68);
    mScript=std::make_unique<ScriptState>();
    auto* L=s.mLua=mScript->Get();

    // LuaPlus keeps the Sim in its global state. A private registry entry
    // on the native VM also identifies the owner of a restored simulation.
    lua_pushlightuserdata(L,&simKey);
    lua_pushlightuserdata(L,this);
    lua_rawset(L,LUA_REGISTRYINDEX);
    CLuaTask::Register(L,s.mStage96C);
    if (host.script) RegisterDoScript(L);
    else {
        RegisterSimDataBindings(L,host.scriptHost);
        LuaInitGroups groups;
        PhysicsLuaBindings physics(groups,s);
        groups.sim.Apply(L);
    }
    if (host.groups) {
        host.groups->core.Apply(L);
        host.groups->sim.Apply(L);
    }
    rules.AttachState(L);
    mAttached=true;
    lua_pushstring(L,launch.mUnknown6c.c_str());
    lua_setglobal(L,"__language");
    RunInit(L,host,"/lua/simInit.lua");
    RunInit(L,host,"/lua/system/saveload.lua");                               // 0x8742f8
    if (host.terrain) host.terrain(*mMap,L);
    else mMap->LoadTerrainTypes(L);                                           // 0x874350
    mTerrain=std::make_unique<SimulationMap>(s);
    if (!mTerrain->LoadCosts(mMapName.c_str(),host.files))
        throw std::runtime_error("unable to initialize simulation path costs");
    mTerrain->Navigation().Paths().InitializeSolvers();

    std::ostringstream trace;
    rules.UpdateDigest(s.mSync,s.mLogFile ? &trace:nullptr);
    if (s.mLogFile) {
        auto text=trace.str();
        std::fwrite(text.data(),1,text.size(),s.mLogFile);
    }
    gpg::MD5Digest digest;
    s.mSync.Final(digest.data());
    SIM_Log(s,"SimChecksum after rules: %s\n",gpg::MD5Context::Hex(digest.data()).c_str());
}
} // namespace Moho
