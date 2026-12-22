#pragma once
#include "stock_world_native.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/UnitMotion.h"
#include <cstring>
#include "../src/moho/SavedGameLaunch.h"
#include "../src/moho/SavedGameSimulation.h"
#include "../src/moho/SavedGameWriter.h"
#include "../src/moho/ScriptState.h"
#include <filesystem>
#include <functional>

namespace stockfiles {
using namespace Moho;
using stockskirmish::Require;
constexpr int checkpoints[]{1,25,100,500,1000,1500,2000,4000};
inline std::string File(int tick,bool live) {
    return (live ? "test-view-":"test-checkpoint-")+std::to_string(tick)+".sav";
}

// Navigation agents are rebuilt at 0x7aaaab. The unit motion component
// carries its actual velocity and previous velocity independently.
inline void TraceMotion(Sim& sim,bool restored) {
    unsigned agents=0,moving=0;
    std::printf("motion %d",sim.mTick);
    for (const auto& [id,e]:sim.mEntities->Entries()) {
        auto* unit=e?e->AsUnit():nullptr;
        if (!unit || !unit->mUnitMotion || unit->IsDestroyed()) continue;
        auto& m=*unit->mUnitMotion;
        std::printf(" %x",id);
        for (auto v:{m.mVelocity,m.mPreviousVelocity}) {
            for (float value:{v.x,v.y,v.z}) {
                std::uint32_t bits;
                std::memcpy(&bits,&value,sizeof(bits));
                std::printf("/%08x",bits);
            }
        }
        if (auto* agent=unit->mNavigationAgent) {
            ++agents;
            auto speed=agent->mSteering.mSpeed;
            if (speed!=0) ++moving;
            if (restored) Require(!speed && !agent->mDisplacement.x && !agent->mDisplacement.z,
                                  "expected a newly registered navigator");
        }
    }
    std::printf("\nnavigators %d %u moving %u\n",sim.mTick,agents,moving);
}

inline void Save(Sim& sim,SimSaveDriver& driver,const std::shared_ptr<LaunchInfoNew>& original,
                 const LuaObject& scenario,bool live=false) {
    int tick=sim.mTick;
    auto path=File(tick,live);
    // The Python harness provides a new private directory for each set.
    Require(!std::filesystem::exists(path) && !std::filesystem::exists(path+".NEW"),
            "checkpoint already exists");
    bool saved=false;
    SavedGameWriter request(path,"test game",{},[&](const SimSaveResult& result) {
        if (!result.success) throw std::runtime_error(result.error);
        Require(!saved,"duplicate save completion");
        saved=true;
    });
    auto header=CaptureGameHeader("test match",int(sim.mFocusArmy),{"Player 1","Player 2"},
                                  scenario,original);
    Require(request.Begin(std::move(header)),"open saved game");
    auto session=std::make_shared<SSessionSaveData>();
    session->mVersion2=true;
    session->mSelectionSets.emplace(0,"command");
    SavedGameManager manager;
    manager.mPresent=tick>=100;
    if (manager.mPresent) {
        manager.mGame.mPlayers.emplace(0,GSMPlayerData{});
        manager.mGame.mPlayers.emplace(1,GSMPlayerData{});
        manager.mGame.mPlayers.rbegin()->second.mDifficulty="normal";
    }
    request.WriteSession(session,manager);
    driver.Request(request);
    if (tick%2) driver.Poll(true,{});
    else Require(driver.SavePending(),"save worker not ready");
    Require(!saved,"save callback ran before host poll");
    driver.Poll(false,{});
    Require(saved && IsSavedGame(path),"unpublished save");
    std::printf("game saved %d %zu %zu\n",tick,sim.mSpawn->ActiveCount(),
                sim.mCommandManager->mCommands.size());
    stockworld::TraceMovement(sim);
    if (live) TraceMotion(sim,false);
}

// A replay with a player view has different entity retirement and command
// traffic from the record-level fixture. Keep its saves and traces separate.
using ViewObserver=std::function<void(Sim&,UserFrameReceiver&,UserOrderContext&,const gpg::Vector3&)>;

inline void Play(Sim& sim,IClientManager& clients,CMarshaller& send,
                 const std::shared_ptr<LaunchInfoNew>& original,const LuaObject& scenario,
                 const ViewObserver& observe={}) {
    draw::Camera camera;
    auto start=stockskirmish::Actor(sim,0).GetPosition();
    camera.SetViewport({0,0},{1366,768});
    camera.SetOrthographic(160,90,1,512);
    camera.SetLookAt({start.x,start.y+88,start.z},start,{0,0,-1});
    SIM_Control(sim).mCameras={camera};
    CSimDriver control(send);
    SimSaveDriver driver(control,sim);
    UserCommandDB db(0);
    SimConsoleContext view;
    view.session=&control;
    UserOrderContext orders(control,db,view);
    orders.rules=sim.mRules;
    VisionDB vision(float(sim.mMap->Width()),float(sim.mMap->Height()));
    UserFrameReceiver receiver(orders,sim.mMap->Width(),sim.mMap->Height());
    receiver.vision=&vision;
    receiver.Player().clients=&clients;
    SimFramePublisher publisher(sim);
    stockskirmish::PublishedScores scores;
    const int initial=sim.mTick;
    int defeat=0,victory=0;
    for (unsigned beat=1;beat<=6001;++beat) {
        const int before=sim.mTick;
        const bool stopped=sim.mStopped;
        send.Advance(1);
        clients.DispatchBeat(beat);
        auto frame=publisher.Publish(beat==1 && initial!=0);
        scores.Observe(frame);
        receiver.Apply(frame);
        control.mBeat=frame.mBeat+1;
        Require(!lua_gettop(sim.mLua) && sim.mTick==before+(stopped ? 0:1),"live beat");
        Require(receiver.tick==sim.mTick && receiver.stopped==stopped &&
                frame.mUpdates.mArmies.size()==2,"live frame");
        if (beat==1) {
            Require(frame.mNewArmies.size()==2 && receiver.FindUnit({0}) &&
                    receiver.Entries().size()>2000,"initial viewer state");
            for (const auto& data:frame.mNewArmies) {
                auto* army=receiver.Player().Army(data.mIndex);
                Require(army && army->Player()==&receiver.Player() && army->mConstant.mIndex==data.mIndex &&
                        army->mConstant.mArmyName==data.mArmyName && army->mConstant.mGrids==data.mGrids &&
                        orders.armies.at(data.mIndex)==&army->mVariable,"player army slot");
            }
        }
        if (observe) observe(sim,receiver,orders,start);
        if ((!initial && sim.mTick==4000) || (initial==4000 && sim.mTick==4100))
            Save(sim,driver,original,scenario,true);
        if (!defeat && frame.mUpdates.mArmies[0].mUnknown160) defeat=sim.mTick;
        if (!victory && frame.mVictoryStats) {
            Require(frame.mArmyStatsSyncRequested,"missing victory stats");
            victory=sim.mTick;
        }
        if (initial) std::printf("live frame %d %zu %zu %d\n",sim.mTick,
            sim.mSpawn->ActiveCount(),receiver.Entries().size(),int(receiver.stopped));
        if (receiver.stopped) break;
    }
    Require(sim.mOthersEjected && sim.mStopped && receiver.stopped &&
            defeat>initial && victory>=defeat && sim.mTick>victory,"live game did not finish");
    stockskirmish::Script(sim.mLua,R"lua(
        assert(ArmyBrains[1]:GetCurrentUnits(categories.COMMAND)==0)
        assert(ArmyBrains[1]:IsDefeated() and not ArmyBrains[2]:IsDefeated())
        assert(ArmyBrains[2]:GetCurrentUnits(categories.COMMAND)==1)
    )lua");
    scores.Verify(sim.mLua);
    std::printf("game completed %d %d %d %d\n",initial,defeat,victory,sim.mTick);
}

inline void Write(RRuleGameRulesImpl& rules,CDiskWatchHost& watch,bool live,
                  const ViewObserver& observe={}) {
    const char* path="/maps/sc2_mp_001/sc2_mp_001.scmap";
    auto original=std::make_shared<LaunchInfoNew>();
    original->mMap=STIMap::LoadTerrain(path);
    original->mUnknown6c="us";
    original->mRandomSeed=73531;
    original->mUnknown68=0;
    original->mCommandSources.push_back({0,"Player 1",0});
    SimBoot boot;
    auto& sim=boot.State();
    SimInit init;
    init.mapName=path;
    boot.InitializeMap(*original,rules,init);
    stockskirmish::Players(*original,sim.mLua,true);
    SimSessionOptions options;
    options.watch=&watch;
    boot.SetupSession(*original,options);
    stockskirmish::CheckStart(sim);
    ScriptState host;
    auto scenario=LuaDecode(original->mScenarioInfo,host.Get());
    freshproduction::LocalClient source(sim);
    if (live) Play(sim,source.clients,source.send,original,scenario,observe);
    else {
        CSimDriver control(source.send);
        SimSaveDriver driver(control,sim);
        for (auto tick:checkpoints) {
            while (sim.mTick<tick) source.Advance();
            Require(sim.mTick==tick && !lua_gettop(sim.mLua),"save beat");
            Save(sim,driver,original,scenario);
        }
    }
    boot.DestroySession();
}

inline void Read(RRuleGameRulesImpl& rules,CDiskWatchHost& watch,int tick,bool live,
                 const ViewObserver& observe={}) {
    ScriptState user;
    SavedGameLaunch launch;
    {
        SavedGameReader reader(File(tick,live));
        Require(reader.Open(),"reopen checkpoint");
        launch=PrepareSavedGameLaunch(reader,user.Get());
    }
    auto& info=*launch.mInfo;
    Require(launch.Session() && launch.Session()->mVersion2 &&
            launch.Session()->mSelectionSets.size()==1 &&
            launch.Session()->mSelectionSets.begin()->second=="command","selection groups");
    Require(launch.mManager && launch.mManager->mPresent==(tick>=100),"manager record");
    if (tick>=100) Require(launch.mManager->mGame.mPlayers.size()==2 &&
            launch.mManager->mGame.mPlayers.rbegin()->second.mDifficulty=="normal","player data");
    Require(launch.mName=="test match" && info.mCommandSources.size()==1 &&
            info.mCommandSources[0].mName=="Player 1" && info.mArmies.size()==2 &&
            info.mOriginal && info.mOriginal->mRandomSeed==73531,"loaded launch");
    auto* L=user.Get();
    auto scenario=LuaDecode(info.mScenarioInfo,L);
    Require(scenario.Push() && lua_istable(L,-1),"scenario data");
    lua_getfield(L,-1,"map");
    Require(lua_isstring(L,-1),"scenario map");
    std::string map=lua_tostring(L,-1);
    lua_pop(L,2);
    info.mMap=STIMap::LoadTerrain(map.c_str());
    info.mUnknown6c=info.mOriginal->mUnknown6c;
    SimInit init;
    init.mapName=map.c_str();
    SimSessionOptions options;
    options.watch=&watch;
    SimBoot boot;
    LaunchSavedGame(boot,info,rules,init,options);
    info.mArchive.reset();
    auto& sim=boot.State();
    Require(sim.mTick==tick && sim.mArmies.size()==2 && !sim.mFocusArmy &&
            !sim.mPreviousFocusArmy && sim.mResources->Deposits().size()==72,"initial state");
    stockworld::CheckBindings(sim);
    stockskirmish::Script(sim.mLua,"assert(ArmyBrains[1]:GetCurrentUnits(categories.COMMAND)==1)");
    std::printf("game loaded %d %zu %zu\n",tick,sim.mSpawn->ActiveCount(),
                sim.mCommandManager->mCommands.size());
    stockworld::TraceMovement(sim);
    if (live) TraceMotion(sim,true);
    {
        auto& clients=*launch.mClients;
        SimulationCommandSink sink{sim};
        CMarshaller send{clients};
        CDecoder decoder{sink,{},sim.mRules,sim.mLua};
        clients.Register(0,31,decoder);
        send.SetCommandSource(0);
        if (live) Play(sim,clients,send,info.mOriginal,scenario,observe);
        else {
            const int steps=tick<=100 ? 20:100;
            for (int i=1;i<=steps;++i) {
                send.Advance(1);
                clients.DispatchBeat(unsigned(i));
                ++sim.mBeat;
                Require(sim.mTick==tick+i && !lua_gettop(sim.mLua),"reloaded simulation advance");
                stockworld::TraceMovement(sim);
            }
            std::printf("game resumed %d %d\n",tick,sim.mTick);
        }
    }
    launch.mClients.reset();
    boot.DestroySession();
}

inline int Run(bool writing,int checkpoint=0,bool live=false) {
    SCM_RegisterReflection();
    SCA_RegisterReflection();
    CScmResourceFactory meshes(&ResourceManager::Get());
    CScaResourceFactory animations(&ResourceManager::Get());
    CDiskWatchHost watch;
    bindtest::Entities host;
    DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
    auto* fs=DISK_GetFileSystem();
    fs->AddSearchPath("data","/",true);
    for (auto name:{"bp.scd","lua.old","loc_US.scd","models.scd"}) fs->AddSearchPath(name,"/",false);
    auto rules=RRuleGameRulesImpl::Create({},nullptr,{&watch});
    Require(rules!=nullptr,"rules failed to load");
    stockskirmish::Errors errors;
    SIM_RegisterArchive();
    SESSION_RegisterSavedGame();
    gpg::SER_RunHelpers();
    if (writing) Write(*rules,watch,live);
    else {
        bool valid=false;
        for (int tick:checkpoints) if (checkpoint==tick) valid=true;
        if (live) valid=checkpoint==4000 || checkpoint==4100;
        Require(valid,"invalid checkpoint tick");
        auto before=stockworld::Instances();
        Read(*rules,watch,checkpoint,live);
        Require(before==stockworld::Instances(),"restored simulation cleanup");
    }
    Require(!errors.count && !errors.fatal,"stock saved-game callback errors");
    return 0;
}
} // namespace stockfiles
