#pragma once
#include "freshgame_native.h"
#include "driver_app.h"
#include "CameraImpl.h"
#include "CameraList.h"
#include "CommandLine.h"
#include "SimDriverConsole.h"
#include "WldMap.h"
#include "WldTerrainRes.h"
#include "WldSessionDriver.h"
#include "WldSessionLua.h"
#include <chrono>
#include <thread>

namespace wlddriver {
using namespace Moho;
inline void Verify(bool ok,unsigned line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"wlddriver:%u\n",line);std::abort(); }
}

struct App final : drivertest::App {
    bool Pending() override { return false; }
    bool ProcessIdle() override { return false; }
    void SleepAlertable(unsigned) override { std::this_thread::yield(); }
    void FloatControl(unsigned value,unsigned mask) override {
        Verify(value==0x20000 && mask==0x30000);
    }
};
struct Workers final : SimWorkerHost {
    using SimWorkerHost::SimWorkerHost;
    void NameThread(const char*) override {}
    void SetPriority(int) override {}
};

// Run one local launch through the production workers. No rendering device,
// player directory, external client or application event loop is involved.
inline void Integration() {
    freshgame::Register();
    RULES_RegisterReflection();
    gpg::SER_RunHelpers();
    DISK_SetFileSystem(std::make_unique<freshgame::Files>());
    App app;
    const char* argv[]{"fixture","/interlocked"};
    CommandLine arguments(2,argv);
    Workers workers(app,arguments);
    CameraImpl camera(256,256);
    CameraList cameras;
    cameras.Add(camera);
    mapbdf::Reader files;
    CDiskWatchHost watch;
    ScriptState shared;
    freshgame::Request request(3);
    request.callbacks=R"(
Sync={seq=1}
function ResetSyncTable() Sync={seq=Sync.seq+1} end
)";
    auto launch=std::make_unique<SessionLaunch>();
    auto start=std::make_shared<LaunchInfoNew>();
    freshgame::Prepare(*start,shared,request);
    launch->mInfo=start;
    launch->mName=mapcosts::source;
    launch->mFlag24=false;
    launch->SetupLocal("player");
    CWldSessionLoaderImpl loader([&](const std::string& name,const std::string&,
                                    CBackgroundTaskControl&,WldSessionLoad& out) {
        Verify(!_stricmp(name.c_str(),mapcosts::source));
        out.script=std::make_unique<ScriptState>();
        Verify(!out.script->Run(R"(
__language='en'
received=0
Sync={seq=0}
function OnSync()
    assert(PreviousSync.seq==received and Sync.seq==received+1)
    received=received+1
end
)","@session"));
        out.rules=std::make_unique<RRuleGameRulesImpl>(shared.Get());
        out.rules->AttachState(out.script->Get());
        out.map=std::make_unique<CWldMap>();
        out.map->mTerrain=CWldTerrainRes::Create();
        out.map->mTerrain->SetMap(std::move(start->mMap));
        out.map->mProps=std::make_shared<CWldProps>();
        return true;
    },true);
    SessionPhase phase;
    SessionLaunchQueue queue(phase);
    SessionExit exit(phase);
    WldDriverFactory factory{workers,shared.Get(),{},{},&cameras,{},{}};
    factory.init.files=&files;
    factory.init.script=freshgame::Load;
    factory.init.terrain=[](STIMap&,lua_State*) { return true; };
    factory.simulation.watch=&watch;
    WldSessionPlayer* player=nullptr;
    factory.attach=[&](WldSessionPlayer& view) {
        Verify(!player && view.orders.rules==view.world.rules.get());
        Verify(view.frames.Player().clients==&view.runtime.Commands().Clients());
        Verify(view.frames.vision==&view.state->vision && &view.tasks==&view.state->tasks);
        Verify(view.frames.Player().armies.size()==start->mArmies.size());
        Verify(view.frames.localArmy==unsigned(start->mUnknown68) && view.view.army==view.frames.localArmy);
        Verify(view.state->scene.map==&view.world.map->mTerrain->Map());
        Verify(view.state->scenario.State()==view.world.script->Get());
        player=&view;
    };
    factory.detach=[&](WldSessionPlayer& view) {
        Verify(player==&view && view.runtime.Control().State()==SimSaveDriver::Stopped);
        Verify(!view.runtime.Control().FramePending() && view.world.script);
        player=nullptr;
    };
    WldSession session(phase,queue,loader,exit,factory);
    WldSessionLua host(phase,queue,session);
    host.Register(shared.Get());
    Verify(!shared.Run("assert(GetSessionClients()==nil and not WorldIsPlaying())","@no-session"));
    session.skipInterface=[] { return true; };
    auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(20);
    auto step=[&] {
        Verify(std::chrono::steady_clock::now()<deadline);
        session.Update(.125f);
        Verify(!player || player->runtime.Control().State()!=SimSaveDriver::Failed);
        std::this_thread::yield();
    };
    queue.Begin(std::move(launch));
    Verify(!shared.Run("assert(WorldIsLoading())","@loading"));
    while (phase.phase!=8) step();
    Verify(player && phase.canRestart && !start->mMap);
    Verify(player->frames.Player().Army(0) && player->orders.armies.size()==request.count);
    Verify(player->view.army==request.focusArmy);
    Verify(player->frames.services==&player->services && player->services.phase==&phase);
    Verify(player->services.terrain==player->world.map->mTerrain.get());
    Verify(player->services.cameras==&cameras);
    Verify(!session.World().script->Run("assert(received==1)","@first-sync"));
    phase.ResumePreparation();
    while (!phase.Playing() || player->frames.tick<1) step();
    Verify(!queue.Pending() && player->runtime.Commands().mCameras.size()==1);
    Verify(!session.World().script->Run("assert(received>=2 and Sync.seq==received)","@next-sync"));
    Verify(host.Current().hasArmy && !host.Current().replay && !host.Current().restrictSpeed);
    Verify(!shared.Run("local c=GetSessionClients() assert(WorldIsPlaying() and c[1].name=='player'"
                       " and c[1]['local'] and c[1].authorizedCommandSources[1]==1)","@playing"));
    phase.RequestExit();
    step();
    Verify(!player && !phase.Active() && !session.Driver() && !session.World().script);
    Verify(!shared.Run("assert(GetSessionClients()==nil and not WorldIsPlaying())","@shutdown"));
    Verify(watch.Empty() && !ScrDiskWatcherTask::InstanceCount() && !CAiBrain::InstanceCount());
    DISK_SetFileSystem({});
}
} // namespace wlddriver
