#pragma once
#include "../src/moho/StockGameData.h"
#include "stock_world_input.h"
#include "../src/moho/LocalReplay.h"
#include "../src/moho/ReplayControls.h"
#include "../src/moho/LuaTable.h"
#include <algorithm>
#include <functional>
#include <stdexcept>

namespace stockreplay {
using namespace Moho;
using stockskirmish::Require;
using Client=freshproduction::LocalClient;

class Recorder : public LocalReplayRecording {
public:
    // Capture from stocksave::Run's fresh-launch hook. Attach to the
    // decoder before stockworld::Session::Prepare dispatches the first beat.
    // A null name allows SaveCopy while playing without auto-saving on exit.
    bool Start(const char* name,Client& client) {
        if (client.beat || client.sim.mBeat || client.sim.mTick || client.initialFrame || client.replayBeats)
            return Fail("Start recording before the first local beat.");
        if (!LocalReplayRecording::Start(name,client.decoder)) return false;
        // Peer dispatch publishes a frame after each agreed beat. Its
        // two sources already provide the sync reports through this
        // decoder. Adding the single-player opening would shift the replay.
        if (client.peerBeat) return true;
        // The original writes a sync for the opening frame and then every
        // simulation checksum period. A spectator only reads these reports.
        client.openingFramePending=true;
        client.sendSyncReports=true;
        return true;
    }
};

namespace detail {
inline std::string Upper(std::string text) {
    for (char& c:text) if (c>='a' && c<='z') c=char(c-'a'+'A');
    return text;
}
inline std::string Field(const LuaObject& table,const char* key) {
    auto* L=table.State();
    Require(L && table.Push() && lua_istable(L,-1),"invalid replay table");
    lua_getfield(L,-1,key);
    size_t size=0;
    auto* data=lua_tolstring(L,-1,&size);
    std::string text=data?std::string(data,size):"";
    lua_pop(L,2);
    return text;
}
inline int Number(const LuaObject& table,const char* key) {
    auto* L=table.State();
    Require(L && table.Push() && lua_istable(L,-1),"invalid replay table");
    lua_getfield(L,-1,key);
    Require(lua_isnumber(L,-1),"invalid replay army field");
    int n=lua_tointeger(L,-1);
    lua_pop(L,2);
    return n;
}

// Derive the launch menu description from the actual tables on the wire.
// The recorded scenario and team bytes themselves go to SimBoot.
inline stockskirmish::Match Describe(const LaunchInfoNew& launch,bool& ai) {
    Require(!launch.mArmies.empty() && launch.mArmies.size()<=8 &&
            launch.mArmies.size()==launch.mTeamInfo.size(),"invalid replay army count");
    ScriptState user;
    auto* L=user.Get();
    auto info=LuaDecode(launch.mScenarioInfo,L);
    auto map=Upper(Field(info,"map"));
    constexpr auto prefix="/MAPS/";
    auto next=map.find('/',6);
    Require(map.compare(0,6,prefix)==0 && next!=std::string::npos,"invalid replay map");
    stockskirmish::Match choice;
    choice.seed=launch.mRandomSeed;
    choice.id=map.substr(6,next-6);
    Require(!choice.id.empty() && choice.id.size()<=64 &&
            choice.id.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")==std::string::npos &&
            map==Upper(choice.Base())+".SCMAP","invalid replay map path");
    auto options=LuaRawField(info,"Options");
    for (auto key:{"Victory","TeamSpawn","NoRushOption","FogOfWar","GameSpeed"}) {
        auto value=Field(options,key);
        if (!value.empty()) choice.settings[key]=std::move(value);
    }
    choice.sides.clear();
    ai=true;
    for (unsigned i=0;i<launch.mTeamInfo.size();++i) {
        auto team=LuaDecode(launch.mTeamInfo[i],L);
        auto& seat=choice.sides.emplace_back();
        seat.army=Field(team,"ArmyName");
        seat.faction=Number(team,"Faction");
        // Keep Team=0 from an unassigned lobby seat and Team=1 from
        // SinglePlayerLaunch.lua distinct. Neither establishes an alliance.
        int recordedTeam=Number(team,"Team");
        Require(recordedTeam>=0,"invalid recorded team");
        seat.team=recordedTeam-1;
        seat.color=unsigned(Number(team,"PlayerColor"));
        // The PC menu includes the AI default even on a human seat.
        // Army creation reads Human first and ignores that default.
        auto human=LuaRawField(team,"Human");
        Require(human.Push(),"missing team control flag");
        bool player=lua_toboolean(L,-1)!=0;
        lua_pop(L,1);
        if (!player) {
            seat.personality=Field(team,"AIPersonality");
            // The seven-argument /aidiff path fills aitype and aiarchetype.
            if (seat.personality.empty()) seat.personality=Field(team,"aitype");
            Require(!seat.personality.empty(),"missing replay AI personality");
        }
        if (i==1) ai=!player;
    }
    choice.ValidateSeats(true);
    return choice;
}
} // namespace detail

class Playback {
    Client& mClient;
    const stockskirmish::Match& mMatch;
    bool mPaused=false,mEnded=false;
    unsigned mTailFrames=0;
public:
    Playback(Client& client,const stockskirmish::Match& choice,unsigned total)
        : mClient(client),mMatch(choice) { mClient.replayBeats=total; }
    const stockskirmish::Match& Match() const { return mMatch; }
    unsigned Beat() const { return mClient.beat; }
    unsigned TotalBeats() const { return mClient.replayBeats; }
    bool Finished() const { return mEnded || mClient.AtReplayEnd(); }
    bool EndRequested() const { return mEnded; }
    bool Paused() const { return mPaused; }
    int Speed() const { return mClient.clients.GameSpeed(); }
    // The observer controls playback time. Never inject pause or speed
    // commands into the recorded player stream.
    void Pause(bool paused) { mPaused=paused; }
    void Speed(int level) { mClient.clients.RequestGameSpeed(ui::ReplayControls::Limit(level)); }
    void End() { mEnded=true; }
    unsigned TailFrames() const { return mTailFrames; }
    // When a recording cuts off during play, the PC client queues a quit
    // and a final advance at EOF. Dispatch it, then publish the stop. These
    // are observer frames and do not change the file's recorded beat count.
    void FinishStream(CSimDriver* observer=nullptr) {
        if (mEnded || mTailFrames || !mClient.AtReplayEnd() || mClient.publishedStop) return;
        while (mTailFrames<2 && !mEnded && !mClient.publishedStop) {
            mClient.send.Advance(1);
            mClient.clients.DispatchBeat(Beat()+(++mTailFrames));
            InputSnapshot state;
            if (observer) {
                if (mClient.sim.mStopped) observer->SetFocusArmy(-1);
                state.Capture(*observer);
            }
            mClient.Publish(false,observer ? &state : nullptr);
        }
    }
    bool Apply(ui::ReplayAction action) {
        if (Finished() && action!=ui::ReplayAction::End) return false;
        int current=Speed();
        ui::ReplayControls controls{mPaused,mEnded,current};
        if (!controls.Apply(action)) return false;
        mPaused=controls.paused;
        mEnded=controls.ended;
        if (current!=controls.speed) Speed(controls.speed);
        return true;
    }
    bool Step(const InputSnapshot* input=nullptr) {
        if (Finished() || mPaused) return false;
        mClient.Advance(input);
        return true;
    }
};

using Observer=std::function<void(Sim&,Client&,Playback&)>;
inline int Run(LocalReplay& stream,Observer observe,const char* gameData=nullptr,
               const char* shaders=nullptr,CD3DDeviceResources* devices=nullptr,
               const stockskirmish::Loading& loading={}) {
    Require(stream.header.mInfo && stream.beats>0,"invalid local replay");
    auto resume=[&](RRuleGameRulesImpl& rules,CDiskWatchHost& watch) {
        auto& launch=*stream.header.mInfo;
        bool ai=false;
        auto choice=detail::Describe(launch,ai);
        auto path=choice.Base()+".scmap";
        loading.Run("Preload Terrain",[&](CBackgroundTaskControl*) {
            launch.mMap=STIMap::LoadTerrain(path.c_str());
        });
        Require(bool(launch.mMap),"missing replay map");
        launch.mUnknown6c=Moho::StockGameData::Language();
        SimInit init;
        init.mapName=path.c_str();
        SimSessionOptions options;
        options.watch=&watch;
        SimBoot boot;
        // Launch the original scenario and team bytes, including every
        // recorded human player, shared source and unassigned observer.
        boot.Launch(launch,rules,init,options);
        auto& sim=boot.State();
        stockskirmish::CheckMatch(sim,choice);
        {
            Client client(sim,stream.MakeClients());
            // A replay starts at zero. It has a prebuilt client manager but
            // no restored frame and no command authority of its own.
            client.launch=&launch;
            client.initialFrame=false;
            client.openingFramePending=stream.initialSync;
            Playback control(client,choice,stream.beats);
            observe(sim,client,control);
            client.onFrame={};
        }
        boot.DestroySession();
        std::printf("replay finished %d beats %u commands %u\n",sim.mTick,stream.beats,stream.commands);
        return 0;
    };
    // WldSession::Preload reads the original launch selection before boot.
    // The replay filename and the current profile do not select its rules.
    return stockskirmish::Run(false,{},gameData,shaders,devices,false,nullptr,{},resume,{},loading,
                             [&] { return stream.header.mInfo->mScenarioMods; });
}

inline int Run(const char* name,Observer observe,const char* gameData=nullptr,
               const char* shaders=nullptr,CD3DDeviceResources* devices=nullptr) {
    LocalReplay stream;
    Require(stream.Open(name?name:""),"invalid local replay");
    return Run(stream,std::move(observe),gameData,shaders,devices);
}
} // namespace stockreplay
