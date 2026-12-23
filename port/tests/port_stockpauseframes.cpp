#include "stock_replay_record_fixture.h"
#include "stock_play_pause.h"
#include "stock_play_clock.h"
#include "stock_objective.h"
#include <cstdio>

namespace {
using namespace Moho;
using stockskirmish::Script;
using stockskirmish::Require;
using World=stockworld::Session;

// Compare the simulation, first-person world and actual UserSync callbacks
// on both the original local command stream and an independent playback.
void Frame(World& s,const SimFrame& f) {
    auto n=s.client.beat;
    if (n<10 || n>13) return;
    bool paused=n==11 || n==12;
    Require(f.mBeat+1==n && f.mTick==(n==13?11:10) && f.mTickComplete!=paused &&
            f.mPausedBy==(paused?0:-1) && s.input.pad.firstBlock==paused &&
            !s.input.pad.secondActive,"pause publication");
    if (paused) Script(s.L,"assert(Sync.PausedBy==1 and Sync.TimeoutsRemaining==-1 and playerSync.paused==1)");
    if (n==13) Script(s.L,"assert(Sync.PausedBy==nil and playerSync.paused==false)");
}

struct Clock {
    explicit Clock(World& world):s(world) {}
    World& s;
    bool paused=false;
    stockplay::PlayerPause owner{s,paused};
    stockplay::LocalClock driver;
    float fraction=1;
    void Update(double seconds) {
        driver.Update(s,paused,seconds,fraction,[&] { s.client.Advance(); });
    }
    void Tick() { Update(.1/GameSpeedMultiplier(s.client.clients.GameSpeed())); }
    void Check(unsigned beat,int tick,bool held) {
        Require(s.client.beat==beat && s.sim.mTick==tick && s.receiver.tick==tick &&
                s.sim.mPausedBy==(held?0:-1) && !s.input.pad.secondActive &&
                s.input.pad.firstBlock==held && !s.driver.mPendingSince,"offline issue clock");
    }
};

void Restart(World& s,ui::GameHud& hud,Clock& clock,stockplay::MatchRecording& recording) {
    for (int i=0;i<10;++i) clock.Tick();
    clock.Check(20,20,false);
    Script(s.L,"UIToggleMainMenu()");
    Require(hud.MenuVisible() && clock.paused,"restart menu open");
    clock.Update(.2);
    clock.Check(21,20,true);
    Script(s.L,"UIToggleMainMenu() assert(not SessionIsPaused())");
    Require(!hud.MenuVisible() && !clock.paused,"restart menu resume");
    // The graphical restart test opens Options immediately after F10.
    // Closing the menu and opening the next panel share one pending batch.
    Script(s.L,"UIToggleMainMenu()");
    hud.ShowMenu(false);
    clock.owner.Enter();
    clock.Update(.2);
    clock.owner.Leave();
    Require(s.driver.mPendingSince && !clock.paused && s.input.pad.secondActive &&
            !s.input.pad.secondBlock && s.client.beat==21 && s.sim.mTick==20 &&
            recording.Beats()==21 && recording.SaveCopy("RestartCopy.SC2Replay"),"restart replay copy");
}

void Orders(World& s,ui::GameHud& hud,Clock& clock,stockplay::MatchRecording& recording,
            stocksave::Session& slot) {
    auto* commander=s.receiver.FindUnit({0});
    Require(commander && commander->mQueue,"commander");
    auto start=commander->mPosition;
    Script(s.L,"SessionTogglePause() assert(SessionIsPaused())");
    Require(clock.paused && s.input.pause.depth==1 && s.input.pad.secondActive &&
            s.input.pad.secondBlock,"pause notification");
    clock.Update(.2);
    clock.Check(11,10,true);
    Script(s.L,"UIToggleMainMenu()");
    Require(hud.MenuVisible() && s.input.pause.depth==2,"nested menu");
    Script(s.L,"UIToggleMainMenu() assert(SessionIsPaused())");
    Require(!hud.MenuVisible() && s.input.pause.depth==1 && clock.paused,"nested resume");
    clock.Update(3);
    clock.Check(11,10,true);

    auto goal=start;
    goal.x+=6;
    SUnitCommand move(UNITCOMMAND_Move);
    move.mTarget={STITARGET_Position,{0xf0000000u},goal};
    s.orders.Issue(UserOrderContext::Units{commander},move,true,false);
    Require(s.driver.mPendingSince && !s.sim.mCommandSequence,"move pending");
    clock.Update(.125);
    clock.Update(.125);
    Require(s.client.beat==11 && !s.sim.mCommandSequence,"no advance at 250 ms");
    clock.Update(.001);
    clock.Check(12,10,true);
    Require(s.sim.mCommandSequence==1 && commander->mPosition.x==start.x &&
            commander->mPosition.z==start.z,"paused command without motion");
    Require(recording.Beats()==12 && recording.SaveCopy("HeldOnly.SC2Replay"),"held clip");
    if (!slot.Save("Held.sav",s)) throw std::runtime_error(slot.LastError());

    Script(s.L,"SessionTogglePause() assert(not SessionIsPaused())");
    Require(!clock.paused && !s.input.pause.depth && s.input.pad.secondActive &&
            !s.input.pad.secondBlock && s.driver.mPendingSince,"resume notification");
    clock.Update(.25);
    Require(s.client.beat==12,"resume at 250 ms");
    clock.Update(.001);
    clock.Check(13,11,false);
    Require(clock.fraction==0,"resume fraction");
    for (int i=0;i<89;++i) clock.Tick();
    clock.Check(102,100,false);
    auto p=commander->mPosition;
    Require(std::hypot(p.x-goal.x,p.z-goal.z)<.5f,"move completed after resume");
    std::puts("pause beat 11 move beat 12 tick 10 resume beat 13 tick 11");
}

int Record(const char* data,bool restart) {
    std::unique_ptr<stockrecord::Title> title;
    std::unique_ptr<SessionLaunch> setup;
    {
        stockfiles::Mount files(data);
        title=std::make_unique<stockrecord::Title>();
        setup=stockrecord::Queue(*title);
        if (restart) {
            SessionRestartData copy;
            copy.Capture(*setup);
            SessionPhase phase{11};
            SessionLaunchQueue queue(phase);
            Require(copy.Begin(queue),"restart launch");
            setup=queue.Take();
        }
    }
    Require(setup && setup->mInfo->mCommandSources.at(0).mId==~0u,"PC pause allowance");
    stockplay::MatchRecording recording(setup.get());
    auto play=[&](Sim& sim,freshproduction::LocalClient& local,stocksave::Session& slot) {
        World s(sim,local);
        s.launch.manager=slot.SkirmishManager();
        Require(recording.Attach(s) && recording.Recording(),"menu recording");
        stockobjective::Assets assets;
        ui::GameHud hud(assets);
        ui::GamePauseBinding binding(s.groups,&hud.PauseMenu());
        s.Prepare("",[&](const SimFrame& f) { if (!restart) Frame(s,f); });
        Require(local.beat==10 && sim.mTick==10 && !s.launch.replay &&
                SIM_Control(sim).players.at(0).pauses==-1,"menu start");
        if (!hud.Load(s.L,1366,768,true)) throw std::runtime_error(hud.Error());
        Require(hud.Update(s.orders,s.receiver,false,0.f,.1f,&s.services),"initial HUD");
        Clock clock{s};
        clock.owner.Bind(hud);
        if (restart) Restart(s,hud,clock,recording);
        else Orders(s,hud,clock,recording,slot);
    };
    int rc=stocksave::Run(true,play,data,nullptr,nullptr,nullptr,nullptr,{},setup.get());
    if (rc) return rc;
    Require(recording.Finish(),"recording finish");
    std::string path=restart?recording.SaveLast():"Held.SC2Replay";
    if (!restart) Require(recording.SaveCopy(path.c_str()),"private replay");
    LocalReplay parsed;
    Require(parsed.Open(path) && parsed.beats==(restart?21u:102u) &&
            parsed.commands==(restart?1u:3u),"menu replay content");
    std::printf("saved %s beats %u commands %u\n",path.c_str(),parsed.beats,parsed.commands);
    return 0;
}

int Play(const char* data,bool held) {
    auto observe=[&](Sim& sim,freshproduction::LocalClient& local,stockreplay::Playback& playback) {
        World s(sim,local);
        s.Prepare("",[&](const SimFrame& f) { Frame(s,f); });
        while (!playback.Finished()) {
            InputSnapshot observer;
            observer.Capture(s.driver);
            Require(playback.Step(&observer),"replay stalled");
        }
        Clock clock{s};
        clock.Update(.5);
        Require(local.beat==(held?12u:102u) && sim.mTick==(held?10:100) &&
                sim.mPausedBy==(held?0:-1) && !playback.Step() && local.AtReplayEnd(),
                "observer EOF");
        Script(s.L,"assert(SessionIsReplay() and not SessionIsPaused())");
    };
    return stockreplay::Run(held?"HeldOnly.SC2Replay":"Held.SC2Replay",observe,data);
}

int Load(const char* data) {
    auto play=[&](Sim& sim,freshproduction::LocalClient& local,stocksave::Session& slot) {
        World s(sim,local);
        s.launch.manager=slot.SkirmishManager();
        s.Prepare("");
        slot.Restore(s);
        Require(slot.Loaded() && !local.beat && sim.mTick==10 && sim.mPausedBy==-1 &&
                SIM_Control(sim).players.at(0).pauses==-1,"restore paused save");
        Clock clock{s};
        Script(s.L,"assert(not SessionIsPaused()) SessionTogglePause()");
        clock.Tick();
        clock.Check(1,10,true);
        Script(s.L,"SessionTogglePause()");
        clock.Update(.251);
        clock.Check(2,11,false);
        std::puts("restored tick 10 pause beat 1 resume beat 2 tick 11");
    };
    return stocksave::Run(true,play,data,nullptr,nullptr,"Held.sav");
}
}

int main(int argc,char** argv) {
    if (argc!=3) return 2;
    try {
        Moho::UserUnit::RegisterReflection();
        std::string mode=argv[2];
        if (mode=="record" || mode=="restart") return Record(argv[1],mode=="restart");
        if (mode=="play" || mode=="held") return Play(argv[1],mode=="held");
        if (mode=="load") return Load(argv[1]);
        return 2;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"stockpauseframes failed at %s\n",e.what());
        return 1;
    }
}
