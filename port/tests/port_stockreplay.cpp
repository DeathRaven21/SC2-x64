#include "rule_entities.h"
#include "../src/moho/DiskBootstrap.h"
#include "rulesdata_fixture.h"
#include "stock_simulation_native.h"
#include "stock_save_session.h"
#include "stock_team_save.h"
#include "../src/moho/ResearchPanel.h"
#include "../src/moho/UnitCreate.h"
#include "../src/moho/Projectile.h"
#include "../src/moho/CUnitCommand.h"
#include <array>

#include "stock_replay_session.h"
#include "stock_replay_frontend.h"
#include "stock_replay_controls.h"
#include "stock_replay_keys.h"
#include "stock_modal_keys.h"
#include "stock_objective.h"
#include "../src/moho/GameHud.h"
#include "../src/moho/GamePauseMenu.h"
#include "../src/moho/MauiFrameInput.h"
#include "../src/moho/MauiKeyCode.h"
#include "stock_replay_record_fixture.h"
#include "stock_replay_continuity.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/SimChecksum.h"

namespace playreplay {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;


static void Steps(freshproduction::LocalClient& client,int n) {
    auto& sim=client.sim;
    for (int i=0;i<n;++i) {
        auto before=sim.mTick;
        client.Advance();
        Require(sim.mTick==before+1 && !lua_gettop(sim.mLua),"advancing local beat");
    }
}

static void Select(stockworld::Session& s,UserUnit& unit) {
    UserSelection selected;
    selected.try_emplace(&unit,&unit);
    s.orders.Select(selected,false);
    Require(s.driver.mSelection.Contains(unit.mId.value),"selected unit");
}

static UserUnit* Factory(stockworld::Session& s) {
    for (auto& item:s.receiver.Entries()) {
        auto* unit=dynamic_cast<UserUnit*>(item.second.object.get());
        if (unit && (unit->mId.value>>20)==0 && unit->mBlueprint->mBlueprintId=="uub0001"
            && !unit->mBeingBuilt && !unit->mDead) return unit;
    }
    return nullptr;
}

static void BuildFactory(stockworld::Session& s,UserUnit& commander) {
    Select(s,commander);
    Script(s.L,"mode.StartCommandMode('build',{name='uub0001'})");
    auto point=s.Aim({688,s.sim.mMap->SurfaceHeight(688,330),330});
    Require(s.input.Handle(s.event,point) && s.input.BuildDrag(),"begin factory");
    s.event.type=MET_ButtonRelease;
    s.event.modifiers=0;
    Require(s.input.Handle(s.event,point) && !s.input.BuildDrag(),"end factory");
    auto* command=commander.mQueue->Last();
    Require(command && command->Type()==UNITCOMMAND_BuildMobile,"factory prediction");
    for (int i=0;i<900 && !Factory(s);++i) Steps(s.client,1);
}


static std::string Digest(gpg::MD5Context data) {
    gpg::MD5Digest value;
    data.Final(value.data());
    return gpg::MD5Context::Hex(value.data());
}

// Record the engine's own sync digest and an independent transcript of
// live objects. Nothing here supplies input to the simulation.
static void Inspect(Sim& sim,const SimFrame&) {
    gpg::MD5Context state;
    state.Init();
    auto add=[&](const auto& x) { state.Update(&x,unsigned(sizeof x)); };
    add(sim.mTick);
    add(sim.mCommandSequence);
    unsigned units=0,orders=0;
    for (const auto& [id,entry]:sim.mEntities->Units()) {
        auto* unit=entry->AsUnit();
        if (!unit) continue;
        ++units;
        add(id);
        auto& bp=unit->GetUnitBlueprint()->mBlueprintId;
        state.Update(bp.c_str(),unsigned(bp.size()+1));
        auto p=unit->GetPosition();
        add(p.x); add(p.y); add(p.z);
        add(unit->IsBeingBuilt());
        add(unit->IsDead());
        if (auto* queue=unit->mCommandQueue) for (auto& command:queue->mCommands) {
            auto* c=command.Get();
            if (!c) continue;
            ++orders;
            add(c->mConstant.mId);
            add(c->mVariable.mType);
            add(c->mVariable.mUnknown60);
            add(c->mVariable.mUnknown64);
            add(c->mVariable.mUnknown70);
            auto target=c->mTarget.Snapshot();
            add(target.mType);
            add(target.mEntity.value);
            add(target.mPosition.x);
            add(target.mPosition.y);
            add(target.mPosition.z);
        }
    }
    for (auto* army:sim.mArmies) {
        auto* economy=army->GetEconomy();
        Require(economy,"missing replay economy");
        for (auto n:economy->mTotals.mTotals) add(n);
        for (auto& value:economy->mTotals.mValues) {
            add(value.mMass);
            add(value.mEnergy);
            add(value.mResearch);
        }
        for (auto& [id,tech]:army->mResearch) {
            add(id); add(tech.mLevel); add(tech.mFlags);
        }
    }
    std::printf("frame %d %u %u %u %s %s\n",sim.mTick,sim.mCommandSequence,units,orders,
                Digest(sim.mSync).c_str(),Digest(state).c_str());
}

// Play the same eight-army game used by the save test through a natural
// finish or thirty minutes of simulation. Compare every published frame
// against a fresh observer process, including the extra stopped frame.
static int TeamGame(const char* data,const char* name,bool replay) {
    auto match=stockplay::TeamSaveCheck::Match();
    stockreplay::Recorder record;
    auto run=[&](Sim& sim,freshproduction::LocalClient& client,stockreplay::Playback* viewer) {
        Require(sim.mArmies.size()==8,"team roster");
        if (!viewer && !record.Start(name,client)) throw std::runtime_error(record.LastError());
        stockworld::Session world(sim,client);
        int victory=-1;
        bool stop=false;
        world.Prepare("factory={}",[&](const SimFrame& f) {
            if (f.mVictoryStats && victory<0) victory=f.mTick;
            if (f.mStopped) stop=true;
            Inspect(sim,f);
        });
        if (viewer) {
            while (viewer->Step()) {}
            Require(viewer->Finished() && viewer->Beat()==viewer->TotalBeats(),"team replay end");
        } else {
            while (!sim.mStopped && sim.mTick<18000) client.Advance();
            world.DeliverStoppedFrame();
            Require(record.Beats()==client.beat,"team record length");
            if (!record.Finish()) throw std::runtime_error(record.LastError());
        }
        Require(!lua_gettop(sim.mLua) && !lua_gettop(world.L),"team script stack");
        Require(stop==sim.mStopped && (stop?(victory>=0 && sim.mOthersEjected):sim.mTick==18000),
                "team terminal state");
        std::printf("team result tick %d victory %d stopped %d beats %u\n",
                    sim.mTick,victory,int(stop),client.beat);
    };
    if (replay)
        return stockreplay::Run(name,[&](Sim& sim,freshproduction::LocalClient& client,
                                         stockreplay::Playback& control) { run(sim,client,&control); },data);
    return stocksave::Run(true,[&](Sim& sim,freshproduction::LocalClient& client,stocksave::Session&) {
        run(sim,client,nullptr);
    },data,nullptr,nullptr,nullptr,&match,
        [&](LaunchInfoNew& info){ Require(record.Capture(info,match.Base()+".scmap"),"capture team match"); });
}

// Keep the stock team replay fixture unchanged. Use a separate Infinite War
// game with a 20-minute no-rush opening and two real teams on opposite shores.
static int LongGame(const char* data,const char* name,bool read) {
    using stockplay::TeamSaveCheck;
    auto match=TeamSaveCheck::Match();
    const unsigned starts[]={3,1,5,7,4,2,6,8};
    for (unsigned i=0;i<match.sides.size();++i) {
        auto& side=match.sides[i];
        side.team=i<4?2:3;
        side.army="ARMY_"+std::to_string(starts[i]);
        if (i) side.personality="Normal";
    }
    match.settings["Victory"]="sandbox";
    match.settings["NoRushOption"]="20";
    match.settings["FogOfWar"]="explored";
    return stocksave::Run(true,[&](Sim& sim,freshproduction::LocalClient& client,stocksave::Session& slot) {
        stockworld::Session world(sim,client);
        world.Prepare("factory={}");
        Require(sim.mArmies.size()==8 && slot.Loaded()==read,"extended roster and session");
        if (read) slot.Restore(world);
        auto until=[&](int target) {
            while (!sim.mStopped && sim.mTick<target) {
                int last=sim.mTick;
                client.Advance();
                Require(sim.mTick==last+1 && !lua_gettop(sim.mLua) && !lua_gettop(world.L),
                        "extended simulation tick");
                if (sim.mTick%1000==0) {
                    int units=0,orders=0;
                    for (auto& [id,e]:sim.mEntities->Units()) {
                        auto* u=e?e->AsUnit():nullptr;
                        if (!u || u->IsDead()) continue;
                        ++units;
                        if (u->mCommandQueue && u->mCommandQueue->Front()) ++orders;
                    }
                    std::printf("Extended tick %d living %d busy %d\n",int(sim.mTick),units,orders);
                }
            }
            Require(sim.mTick==target && !sim.mStopped && world.receiver.tick==target,"extended checkpoint");
        };
        if (!read) until(17990);
        auto& acu=stockskirmish::Actor(sim,0);
        Require(!acu.IsDead() && acu.mCommandQueue,"extended local commander");
        if (!read) {
            auto target=acu.GetPosition();
            target.x+=8;
            target.y=sim.mMap->TerrainSample(target.x,target.z);
            SUnitCommand order(UNITCOMMAND_Move);
            order.mId=160;
            order.mTarget={STITARGET_Position,{0xf0000000u},target};
            BVIntSet selected;
            selected.Add(0);
            client.send.IssueCommand(selected,order,true,false);
            until(18000);
        }
        Require(sim.mTick==18000,"thirty minute checkpoint");
        auto* active=acu.mCommandQueue->Front();
        Require(active && active->mVariable.mType==UNITCOMMAND_Move,"extended outstanding move");
        auto dest=active->mTarget.Snapshot().mPosition;
        auto at=acu.GetPosition();
        std::printf("Extended %s %d state %s commander %.6f %.6f goal %.6f %.6f\n",
                    read?"restore":"save",int(sim.mTick),TeamSaveCheck::Digest(TeamSaveCheck::Snapshot(sim)).c_str(),
                    at.x,at.z,dest.x,dest.z);
        if (!read && !slot.Save(name,world)) throw std::runtime_error(slot.LastError());
        until(18160);
        auto end=acu.GetPosition();
        std::printf("Extended arrival %d at %.6f %.6f\n",int(sim.mTick),end.x,end.z);
        Require(!acu.IsDead() && !acu.mCommandQueue->Front() &&
                std::hypot(end.x-dest.x,end.z-dest.z)<1.f &&
                std::hypot(end.x-at.x,end.z-at.z)>1.f,"completed extended movement");
    },data,nullptr,nullptr,read?name:nullptr,read?nullptr:&match);
}

static void CheckWorld(stockworld::Session& s) {
    auto& sim=s.sim;
    auto* factory=Factory(s);
    Require(factory && factory->mQueue && s.receiver.tick==sim.mTick,"lost factory");
    auto* commander=s.receiver.FindUnit({0});
    Require(commander && !commander->mQueue->First(),"outstanding move");
    unsigned built=0;
    for (auto& [id,entry]:s.receiver.Entries()) {
        auto* u=dynamic_cast<UserUnit*>(entry.object.get());
        if (u && (id>>20)==0 && !u->mBeingBuilt && u->mBlueprint->mBlueprintId=="uul0101")
            ++built;
    }
    Require(built>0,"no manufactured tanks");
    unsigned level=0;
    for (auto& [id,tech]:sim.mArmies.at(0)->mResearch)
        if (tech.mName=="ULB_REGENERATION" || tech.mName=="ULB_RADAR") level+=tech.mLevel;
    Require(level==2,"missing research");
    auto p=commander->mPosition;
    std::printf("world tick %d commander %.6f %.6f factory %u tanks %u research %u",
                sim.mTick,p.x,p.z,factory->mId.value,built,level);
    for (unsigned i=1;i<sim.mArmies.size();++i) {
        auto* brain=sim.mArmies[i]->GetBrain();
        unsigned count=0;
        for (auto& pair:sim.mEntities->Units()) if ((pair.first>>20)==i) ++count;
        Require(brain && brain->mSkirmish && count>3,"AI did not expand");
        std::printf(" army%u %u",i,count);
    }
    std::puts("");
    Require(!lua_gettop(sim.mLua),"unbalanced Lua");
}

static void Record(Sim& sim,freshproduction::LocalClient& client,stockreplay::Recorder& record,
                   const char* name) {
    Require(!record.Start("../not_a_match.SC2Replay",client),"path accepted");
    Require(!record.Start("aux.SC2Replay",client),"reserved name accepted");
    Require(!record.Start("Taken.SC2Replay",client),"existing file accepted");
    if (!record.Start(name,client)) throw std::runtime_error(record.LastError());
    stockworld::Session s(sim,client);
    s.Prepare("factory={}",[&](const SimFrame& f){ Inspect(sim,f); });
    auto* commander=s.receiver.FindUnit({0});
    Require(commander && commander->mQueue,"missing commander");
    BuildFactory(s,*commander);
    auto* factory=Factory(s);
    Require(factory && factory->mQueue,"factory not built");
    Select(s,*factory);
    Script(s.L,"IssueBlueprintCommand('BuildFactory','uul0101',5,false)");
    ResearchPanel tree(s.L,s.orders);
    tree.Load();
    Require(tree.TryResearch("ULB_REGENERATION"),"regeneration");
    Steps(client,12);
    Require(record.SaveCopy("Midpoint.SC2Replay") && !record.SaveCopy("Midpoint.SC2Replay") &&
            !record.SaveCopy("Taken.SC2Replay"),
            "save a copy without replacing");
    Select(s,*factory);
    Script(s.L,"IssueBlueprintCommand('BuildFactory','uul0002',1,false)");
    Require(tree.TryResearch("ULB_RADAR"),"radar");
    Steps(client,15);
    auto goal=commander->mPosition;
    goal.x+=8;
    SUnitCommand move(UNITCOMMAND_Move);
    move.mTarget={STITARGET_Position,{0xf0000000u},goal};
    Select(s,*commander);
    auto selection=s.orders.Selected();
    s.orders.Issue(selection,move,true,false);
    Steps(client,180);
    auto p=commander->mPosition;
    Require(std::hypot(p.x-goal.x,p.z-goal.z)<.5f,"move failed");
    CheckWorld(s);
    Require(record.Beats()==client.beat && record.Recording(),"missing recorded beats");
    if (!record.Finish()) throw std::runtime_error(record.LastError());
    Require(!record.Recording() && record.Finish() && !record.SaveCopy(name),"final recording");
}

// Exercise the PC key map through its Lua actions and this session's own
// in-memory profile. The replay is held, so only the local rate can change.
static void CheckRateKeys(stockworld::Session& s,stockreplay::Controller& watch) {
    auto& keys=UIKeyMap::Get();
    constexpr int plus=0x6b,minus=0x6d,star=0x6a,equals=0xbb,dash=0xbd;
    Require(keys.Parse("NumPlus")==plus && keys.Parse("NumMinus")==minus &&
            keys.Parse("NumStar")==star && keys.Parse("Equals")==equals && keys.Parse("Minus")==dash,
            "PC rate key names");
    Script(s.L,R"lua(
local mapper=import('/lua/keymap/keymapper.lua')
local map=mapper.GetCurrentKeyMap()
assert(SessionIsReplay() and not SessionIsCampaign() and not DebugFacilitiesEnabled())
assert(map.NumPlus=='increase_game_speed' and map.NumMinus=='decrease_game_speed')
assert(map.NumStar=='reset_game_speed' and not map.Equals and not map.Minus)
assert(not mapper.GetUserKeyMap())
)lua");
    auto key=[&](int code,int expected,bool shift=false,unsigned flags=0) {
        MauiKeyEvent event{MET_Char,KeycodeMSWToMaui(code),code,shift,false,false};
        keys.HandleKey(event,flags);
        watch.Update(0.);
        Require(!lua_gettop(s.L) && watch.Paused() && s.receiver.tick==10,"held replay clock");
        if (watch.Speed()!=expected || watch.hud.DisplayedSpeed()!=expected)
            throw std::runtime_error("Replay key "+keys.Name(code)+" expected "+
                std::to_string(expected)+" got "+std::to_string(watch.Speed()));
    };
    key(equals,0);
    key(equals,0,true);
    key(dash,0);
    key(plus,1);
    key(plus,1,false,0x40000000);
    key(minus,0);
    key(minus,-1);
    auto phase=std::exchange(s.phase.phase,1);
    key(plus,-1);
    s.phase.phase=phase;
    Script(s.L,"import('/lua/ui/game/gamemain.lua').supressExitDialog=true");
    key(minus,-1);
    key(star,0); // Reset invokes the world command directly.
    Script(s.L,"import('/lua/ui/game/gamemain.lua').supressExitDialog=nil");

    Script(s.L,R"lua(
local mapper=import('/lua/keymap/keymapper.lua')
mapper.SetUserKeyMapping('Equals','NumPlus','increase_game_speed')
mapper.SetUserKeyMapping('Minus','NumMinus','decrease_game_speed')
mapper.SetUserKeyMapping('Shift-Equals','NumStar','reset_game_speed')
local map=mapper.GetUserKeyMap()
assert(map.Equals=='increase_game_speed' and map.Minus=='decrease_game_speed')
assert(map['Shift-Equals']=='reset_game_speed' and not map.NumPlus and not map.NumMinus and not map.NumStar)
)lua");
    keys.Clear();
    keys.Load(s.L);
    key(plus,0);
    key(equals,1);
    key(star,1);
    key(minus,1);
    key(equals,0,true);
    key(dash,-1);
    Script(s.L,"import('/lua/keymap/keymapper.lua').ClearUserKeyMap()");
    keys.Clear();
    keys.Load(s.L);
    key(equals,-1);
    key(star,0);
}

// The world key map opens the menu. Once it is open the player admits
// only its bound toggle, including a physically held modifier.
static void CheckMenuKeys(stockworld::Session& s,ui::GameHud& game,stockreplay::Controller& watch) {
    auto& keys=UIKeyMap::Get();
    stockplay::ModalKeys menu;
    bool ctrl=false;
    auto control=[&](bool down) {
        ctrl=down;
        menu.Track(down?WM_KEYDOWN:WM_KEYUP,VK_CONTROL);
    };
    auto press=[&](int key,bool open,unsigned flags=0) {
        menu.Track(WM_KEYDOWN,key);
        if (game.MenuVisible()) menu.Handle(key,flags,"UI_Lua UIToggleMainMenu()");
        else {
            MauiKeyEvent event{MET_Char,KeycodeMSWToMaui(key),key,false,ctrl,false};
            keys.HandleKey(event,flags);
        }
        menu.Track(WM_KEYUP,key);
        watch.Update(0.);
        Require(game.MenuVisible()==open && watch.Paused()==open && !watch.hud.Paused() &&
                s.input.pause.depth==int(open) && !lua_gettop(s.L),"observer pause menu mapping");
    };
    Script(s.L,R"lua(
local mapper=import('/lua/keymap/keymapper.lua')
mapper.SetUserKeyMapping('F9','F10','toggle_main_menu')
mapper.SetUserKeyMapping('F10','Pause','pause')
local map=mapper.GetUserKeyMap()
assert(map.F9=='toggle_main_menu' and map.F10=='pause' and not map.Pause)
)lua");
    keys.Clear();
    keys.Load(s.L);
    press(VK_F9,true);
    press(VK_F10,true); // No replay-button pause through the menu.
    press(VK_F9,true,1u<<30);
    MauiSceneTarget focus;
    focus.AcquireKeyboardFocus(false);
    press(VK_F9,true);
    focus.AbandonKeyboardFocus();
    press(VK_F9,false);
    // IN_BindKey keeps a trailing space. Preserve modifiers across mouse
    // capture changes, but release them when the window loses focus.
    Console::Get().Execute("IN_BindKey Ctrl-F8 UI_Lua UIToggleMainMenu()");
    press(VK_F9,true);
    press(VK_F8,true);
    control(true);
    menu.Track(WM_KILLFOCUS,0);
    ctrl=false;
    press(VK_F8,true);
    control(true);
    menu.Track(WM_CAPTURECHANGED,0);
    press(VK_F8,false);
    control(false);
    Script(s.L,"import('/lua/keymap/keymapper.lua').ClearUserKeyMap()");
    keys.Clear();
    keys.Load(s.L);
    // This matches the graphical CheckReplay remap without changing the profile.
    Script(s.L,R"lua(
local map=import('/lua/keymap/keymapper.lua').GetKeyMappings()
IN_AddKeyMapTable({['Ctrl-F9']=map.F10,F10=map.Pause})
)lua");
    control(true);
    press(VK_F9,true);
    press(VK_F9,false); // Control held through entry.
    press(VK_F9,true);
    control(false);
    press(VK_F10,true);
    press(VK_F9,true);
    control(true);
    press(VK_F9,false);
    control(false);
    keys.Clear();
    keys.Load(s.L);
    press(VK_F10,true);
    press(VK_F10,false);
    std::puts("observer menu custom keys focus repeat and pause isolation passed");
}

static void CheckTabKeys(stockworld::Session& s,stockreplay::Controller& watch) {
    auto& keys=UIKeyMap::Get();
    auto press=[&](int code,bool shift,bool ctrl,bool reserved,bool paused,int speed,unsigned flags=0) {
        const bool blocked=stockreplay::BlocksObserverAction(code,shift,ctrl,false);
        Require(blocked==reserved,"blocked observer action");
        if (!blocked) {
            MauiKeyEvent event{MET_Char,KeycodeMSWToMaui(code),code,shift,ctrl,false};
            keys.HandleKey(event,flags);
        }
        watch.Update(0.);
        Require(watch.Paused()==paused && watch.hud.Paused()==paused &&
                s.input.pause.depth==int(paused) && watch.Speed()==speed &&
                watch.hud.DisplayedSpeed()==speed && s.receiver.tick==10 &&
                s.db.mSource==255 && !lua_gettop(s.L),"remapped observer key state");
    };
    press(VK_TAB,false,false,true,false,0);
    press('K',false,true,true,false,0);
    Script(s.L,R"lua(
local mapper=import('/lua/keymap/keymapper.lua')
local map=mapper.GetCurrentKeyMap()
assert(map.Tab=='toggle_research_menu' and map.Pause=='pause')
mapper.SetUserKeyMapping('F9','Tab','toggle_research_menu')
mapper.SetUserKeyMapping('Tab','Pause','pause')
mapper.SetUserKeyMapping('Ctrl-Tab','NumPlus','increase_game_speed')
mapper.SetUserKeyMapping('Shift-Tab','NumMinus','decrease_game_speed')
)lua");
    keys.Clear();
    keys.Load(s.L);
    press(VK_F9,false,false,true,false,0);
    press(VK_PAUSE,false,false,false,false,0);
    MauiSceneTarget focus;
    focus.AcquireKeyboardFocus(false);
    press(VK_TAB,false,false,false,false,0);
    focus.AbandonKeyboardFocus();
    press(VK_TAB,false,false,false,true,0);
    press(VK_TAB,false,false,false,true,0,1u<<30);
    press(VK_TAB,false,true,false,true,1);
    press(VK_TAB,false,true,false,true,1,1u<<30);
    press(VK_TAB,true,false,false,true,0);
    press(VK_TAB,false,false,false,false,0);
    Script(s.L,"import('/lua/keymap/keymapper.lua').ClearUserKeyMap()");
    keys.Clear();
    keys.Load(s.L);
    press(VK_TAB,false,false,true,false,0);
    std::puts("observer Tab remaps pause and speed with focus and repeat guards passed");
}

// Run the same recording through the PC replay panel. Compare every
// resulting world frame against the command stream from the fresh game.
static void Watch(Sim& sim,freshproduction::LocalClient& client,stockreplay::Playback& control) {
    using Action=ui::ReplayAction;
    stockworld::Session s(sim,client);
    int priorCalls=0;
    s.session.blockPause=[&] { ++priorCalls; return false; };
    {
        stockreplay::Controller pending(s,control);
        Require(s.session.PauseBlocked() && !priorCalls && !pending.Paused(),
                "consume toggle before replay scene");
    }
    Require(!s.session.PauseBlocked() && priorCalls==1,"restore previous pause handler");
    s.session.blockPause={};
    stockreplay::Controller watch(s,control);
    stockobjective::Assets assets;
    ui::GameHud game(assets);
    ui::GamePauseBinding menuKey(s.groups,&game.PauseMenu());
    const bool opening=client.openingFramePending;
    unsigned starts=0;
    s.Prepare("factory={}",[&](const SimFrame& frame) {
        if (!control.Beat()) {
            SimChecksum sum{};
            Require(opening && !starts && !frame.mBeat && !frame.mTick &&
                    !frame.mNewArmies.empty() && !frame.mNewUnits.empty() &&
                    SIM_ReadChecksum(sim,0,sum) && sum!=SimChecksum{},
                    "initial PC replay frame");
            ++starts;
        }
        watch.Observe(frame);
        if (control.TailFrames()) {
            Require(frame.mBeat==control.Beat()+starts+control.TailFrames()-1 &&
                    frame.mTick==int(control.Beat())+1 && sim.mOthersEjected &&
                    frame.mStopped==(control.TailFrames()==2),"PC end-of-stream publication");
        } else Inspect(sim,frame);
    });
    Require(starts==unsigned(opening) && !client.openingFramePending &&
            sim.mBeat==control.Beat()+starts,"one opening publication per PC replay");
    Require(control.Beat()==std::min(10u,control.TotalBeats()) && s.db.mSource==255 &&
            s.driver.mFocusArmy==-1 && s.receiver.FocusArmy()==~0u,"observer startup");
    Script(s.L,"assert(SessionIsReplay() and IsObserver() and GetFocusArmy()==-1) "
               "assert(SessionGetLocalCommandSource()==0 and not SessionIsPaused())");

    BasicBDFLoadInterface io;
    gpg::Bdf bdf(io);
    auto key=ui::ScenePath("hud_replay");
    auto path=DISK_GetFileSystem()->Resolve(key.c_str());
    ui::Scene scene;
    Require(!path.empty(),"find replay control scene");
    Require(DISK_LoadBdf(bdf,path.c_str())==gpg::Bdf::Ok,"read replay control scene");
    Require(scene.Load(bdf,1280,720),"decode replay control scene");
    Require(watch.hud.Initialize(std::move(scene)),"bind replay control buttons");
    auto button=[&](const char* name,bool down,unsigned key=1) {
        auto* e=watch.hud.Find(name);
        Require(e && e->enabled && e->visible,name);
        auto r=e->rect;
        int x=(r.x0+r.x1)/2,y=(r.y0+r.y1)/2;
        Require(watch.hud.Pick(x,y)==e && watch.Button(down,x,y,key),"pressed replay button");
    };
    auto click=[&](const char* name) { button(name,true);button(name,false); };
    auto finishedToggle=[&] {
        Script(s.L,"SessionTogglePause() assert(not SessionIsPaused())");
        Require(watch.Finished() && !watch.Paused() && !control.Paused() && !watch.hud.Paused() &&
                !s.input.pause.depth && !control.Step(),"consume toggle at replay end");
    };
    watch.Update(.05);
    if (control.TotalBeats()<=10) {
        finishedToggle();
        Require(control.Finished() && !control.Step() && client.AtReplayEnd() &&
                !client.TryAdvance(),"short replay boundary");
        client.Advance();
        watch.Update(60.);
        Require(watch.Finished() && watch.hud.Finished() && watch.Fraction()==1.f &&
                control.Beat()==control.TotalBeats() && sim.mTick==int(control.Beat())+1 &&
                control.TailFrames()==2 && sim.mStopped && s.receiver.stopped &&
                s.receiver.tick==sim.mTick && !watch.ReturnToTitle() && !watch.Apply(Action::Pause) &&
                !watch.Apply(Action::SpeedUp) && !watch.Focus(0),"short replay final frame");
        if (control.TotalBeats()<10)
            Require(watch.hud.Find("label_clock")->style.text=="00:00:00","subsecond replay clock");
        click("b_end_lit");
        Require(watch.ReturnToTitle() && !watch.Pressed() && !lua_gettop(s.L),"short replay close");
        std::printf("observer stopped after %u recorded beats\n",control.Beat());
        return;
    }
    // The observer installs its replay flag after loading the ordinary
    // HUD. Neither the hidden minimap nor its menus can claim world input.
    if (!game.Load(s.L,1280,720)) throw std::runtime_error(game.Error());
    auto hit=[&](const char* name) {
        auto* item=game.Find(name);
        Require(item!=nullptr,name);
        auto r=item->rect;
        return game.At((r.x0+r.x1)/2,(r.y0+r.y1)/2);
    };
    Require(game.TopVisible() && game.MapVisible() && hit("menu")==game.Find("menu") &&
            hit("map_image"),"ordinary HUD before replay attachment");
    auto& pause=game.PauseHost();
    pause.hidden=true;
    Require(!game.TopVisible() && !game.MapVisible() && !hit("menu") && !hit("map_image"),
            "hidden player HUD");
    pause.hidden=false;
    Require(game.TopVisible() && game.MapVisible(),"restore ordinary HUD");
    pause.replay=true;
    pause.BindPlayer(s.input,s.driver);
    auto observer=[&] {
        if (!game.Update(s.orders,s.receiver,false,watch.Fraction(),0,&s.services))
            throw std::runtime_error(game.Error());
        Require(!game.TopVisible() && !game.MapVisible() && !hit("menu") && !hit("map_image") &&
                !hit("b_minimap") && watch.hud.Find("label_clock"),"observer top panel input");
        auto* army=s.receiver.Player().Army(s.receiver.FocusArmy());
        auto& units=game.BuildersFor(*game.Find("btn_acu"));
        if (!army) Require(units.empty(),"observer retains no commander");
        else {
            auto& values=army->mVariable.mEconomy.mValues[0];
            Require(!units.empty() && (units.front()>>20)==s.receiver.FocusArmy() &&
                    game.Status().mass==std::to_string(int(values.mMass)) &&
                    game.Status().energy==std::to_string(int(values.mEnergy)),
                    "focused observer commander and economy");
        }
    };
    observer();
    auto& keys=UIKeyMap::Get();
    keys.Clear();
    Require(keys.Initialize(s.L) && keys.Parse("F10")==0x79,"PC observer pause binding");
    auto toggleMenu=[&] {
        MauiKeyEvent key{MET_Char,KeycodeMSWToMaui(0x79),0x79,false,false,false};
        keys.HandleKey(key,0);
        Require(!lua_gettop(s.L),"observer key stack");
    };
    toggleMenu();
    watch.Update(.1);
    Require(watch.Paused() && control.Paused() && !watch.hud.Paused() &&
            s.input.pause.depth==1,"menu hold does not flip the replay button");
    Script(s.L,"assert(SessionIsPaused())");
    Require(game.MenuVisible() && !game.TopVisible() && hit("b_resume")==game.Find("b_resume") &&
            !game.Find("b_save")->enabled && !game.Find("b_load")->enabled &&
            !game.Find("b_restart")->enabled,"observer pause menu remains available");
    toggleMenu();
    watch.Update(0.);
    Require(!game.MenuVisible() && !game.TopVisible() && !watch.Paused() && !control.Paused(),
            "resume observer");
    CheckMenuKeys(s,game,watch);
    CheckTabKeys(s,watch);
    Require(keys.Parse("Pause")==0x13,"PC replay pause key");
    auto pauseKey=[&](unsigned flags) {
        MauiKeyEvent key{MET_Char,KeycodeMSWToMaui(0x13),0x13,false,false,false};
        keys.HandleKey(key,flags);
        Require(!lua_gettop(s.L),"replay pause key stack");
    };
    pauseKey(0);
    Require(watch.Paused() && watch.hud.Paused() && control.Paused() &&
            s.input.pause.depth==1,"stock tabs pause action");
    pauseKey(0x40000000);
    Require(watch.Paused() && watch.hud.Paused() && s.input.pause.depth==1,"ignore key repeat");
    CheckRateKeys(s,watch);
    toggleMenu();
    watch.Update(.1);
    Require(game.MenuVisible() && watch.hud.Paused() && s.input.pause.depth==2,"pause under menu");
    toggleMenu();
    watch.Update(0.);
    Require(!game.MenuVisible() && watch.Paused() && watch.hud.Paused() && s.input.pause.depth==1,
            "menu release preserves replay pause");
    click("b_play");
    Require(!watch.Paused() && !watch.hud.Paused() && !control.Paused(),"mouse resumes key pause");
    keys.Clear();
    Require(control.TotalBeats()>50,"observer test length");
    Require(control.Beat()==10 && watch.Fraction()==.5f &&
            watch.hud.Find("label_clock")->style.text=="00:00:01","fractional replay tick");
    button("b_pause",true);
    Require(watch.Pressed() && watch.Button(false,-1,-1) && !watch.Pressed() &&
            !watch.Paused(),"release outside replay panel");
    button("b_pause",true);watch.CancelPointer();button("b_pause",false);
    button("b_pause",true,3);button("b_pause",false,3);
    Require(!watch.Paused() && !watch.Pressed(),"cancel and alternate button");
    s.input.pause.blocked=true;
    Script(s.L,"SessionTogglePause() assert(not SessionIsPaused())");
    watch.Update(0.);
    Require(!watch.Paused() && !control.Paused() && !s.input.pause.depth && watch.hud.Paused(),
            "blocked pause still changes replay button");
    click("b_play");
    Require(!watch.Paused() && !watch.hud.Paused() && !s.input.pause.depth,"blocked resume");
    s.input.pause.blocked=false;
    click("b_pause");
    watch.Update(1.);
    Require(watch.Paused() && watch.hud.Paused() && control.Paused() && !control.Step() &&
            s.input.pause.depth==1 && s.input.pad.thirdBlock && !s.input.pad.secondActive &&
            control.Beat()==10 && watch.Fraction()==.5f,"replay pause without an order");
    Script(s.L,"assert(SessionIsPaused())");
    auto& console=Console::Get();
    console.Execute("WLD_GameSpeed 42");
    watch.Update(.1);
    Require(watch.Paused() && watch.Speed()==10 && watch.hud.DisplayedSpeed()==10 &&
            control.Beat()==10,"set console replay speed while paused");
    console.Execute("WLD_DecreaseSimRate");
    Require(watch.Speed()==9,"decrease console replay speed");
    console.Execute("WLD_IncreaseSimRate");
    Require(watch.Speed()==10,"increase console replay speed");
    console.Execute("WLD_ResetSimRate");
    Require(!watch.Speed(),"reset console replay speed");
    click("b_speed_plus");
    Require(watch.Speed()==1 && watch.hud.DisplayedSpeed()==1,"increase replay speed");
    click("b_speed_minus");
    click("b_speed_minus");
    Require(watch.Speed()==-1 && watch.hud.DisplayedSpeed()==-1,"reduce replay speed");
    Require(watch.Apply(Action::NormalSpeed) && !watch.Speed(),"restore replay speed");
    click("b_play");
    Require(!watch.Paused() && !control.Paused() && !s.input.pause.depth,"replay resume");

    Script(s.L,"assert(not SessionIsPaused() and GetGameSpeed()==0) "
               "SessionRequestPause()");
    watch.Update(.1);
    Require(watch.Paused() && control.Paused() && !watch.hud.Paused() && control.Beat()==10,
            "separate Lua hold leaves replay button alone");
    Script(s.L,"SessionTogglePause() assert(SessionIsPaused())");
    Require(watch.hud.Paused() && s.input.pause.depth==2,"nested replay pause");
    click("b_play");
    watch.Update(.1);
    Require(!watch.hud.Paused() && watch.Paused() && control.Paused() &&
            s.input.pause.depth==1 && control.Beat()==10,"replay leaves earlier hold intact");
    Script(s.L,"SessionResume()");
    watch.Update(0.);
    Require(!watch.Paused() && !control.Paused() && watch.Fraction()==.5f,"Lua replay resume");
    Script(s.L,"SessionTogglePause() assert(SessionIsPaused())");
    Require(control.Paused() && !control.Step() && watch.hud.Paused(),"immediate Lua replay pause");
    Script(s.L,"SessionTogglePause() assert(not SessionIsPaused())");
    Require(!control.Paused() && !watch.hud.Paused() && !s.input.pause.depth,
            "immediate Lua replay resume");
    Require(!watch.Focus(-2) && !watch.Focus(int(sim.mArmies.size())) && watch.Focus(0) &&
            s.driver.mFocusArmy==0 && s.receiver.FocusArmy()==~0u,"deferred replay focus");
    watch.Update(.05);
    Require(control.Beat()==11 && s.receiver.FocusArmy()==0 && sim.mFocusArmy==0,"follow first army");
    observer();
    Script(s.L,"assert(SessionIsReplay() and not IsObserver() and GetFocusArmy()==1) "
               "assert(playerSync.focus.old==-1 and playerSync.focus.new==1) "
               "assert(SessionGetLocalCommandSource()==0)");
    auto* commander=s.receiver.FindUnit({0});
    Require(commander && commander->mQueue,"observer commander");
    auto* last=commander->mQueue->Last();
    bool sent=false;
    s.orders.onIssued=[&](const auto&,const auto&,bool) { sent=true; };
    s.orders.Issue(UserOrderContext::Units{commander},SUnitCommand(UNITCOMMAND_Stop),true,false);
    s.orders.onIssued={};
    Require(!sent && commander->mQueue->Last()==last && s.db.AllocateId()==~0u,
            "focus gave the observer command authority");

    Select(s,*commander);
    Script(s.L,"SetFocusArmy(2)");
    watch.Update(.1);
    Require(s.receiver.FocusArmy()==1 && sim.mFocusArmy==1 && s.view.selected.empty() &&
            !s.driver.mSelection.Contains(0),"Lua observer focus clears old selection");
    observer();
    Script(s.L,"assert(GetFocusArmy()==2 and playerSync.focus.old==1 and playerSync.focus.new==2) "
               "SetFocusArmy(-1)");
    watch.Update(.1);
    Require(s.receiver.FocusArmy()==~0u && sim.mFocusArmy==~0u,"return to observer");
    observer();
    Script(s.L,"assert(IsObserver() and GetFocusArmy()==-1) "
               "assert(playerSync.focus.old==2 and playerSync.focus.new==-1) "
               "SetGameSpeed(10)");
    auto before=control.Beat();
    watch.Update(.1);
    Require(control.Beat()==before+10 && watch.Speed()==10 && watch.hud.DisplayedSpeed()==10,
            "tenfold replay clock");
    watch.Apply(Action::NormalSpeed);
    while (!watch.Finished()) {
        auto first=control.Beat();
        watch.Update(.25);
        Require(first<control.Beat(),"stalled replay clock");
    }
    watch.Refresh();
    Require(control.TailFrames()==2 && sim.mStopped && s.receiver.stopped &&
            sim.mTick==int(control.Beat())+1 && sim.mBeat==control.Beat()+starts+2 &&
            control.Beat()==control.TotalBeats() && watch.Fraction()==1.f &&
            watch.hud.Finished() && !watch.ReturnToTitle() && !watch.Apply(Action::Pause) &&
            !watch.Apply(Action::SpeedDown) && !watch.Focus(0),"hold replay final frame");
    finishedToggle();
    if (control.TotalBeats()>=400) CheckWorld(s);
    observer();
    click("b_end_lit");
    Require(watch.ReturnToTitle() && !watch.Pressed() && !lua_gettop(s.L),"end replay to title");
    std::puts("observer pause speed focus commands and end passed");
}

static void Replay(Sim& sim,freshproduction::LocalClient& client,stockreplay::Playback& control) {
    auto* local=client.clients.LocalClient();
    Require(local && local->mIndex==1 && local->mCommandSource==255 && client.clients.ClientCount()==2,
            "observer slot");
    auto& match=control.Match();
    Require(match.id=="SC2_MP_001" && match.sides.size()==sim.mArmies.size(),"replay launch");
    if (control.TotalBeats()<=10) return Watch(sim,client,control);
    stockworld::Session s(sim,client);
    s.Prepare("factory={}",[&](const SimFrame& f){ Inspect(sim,f); });
    using Action=ui::ReplayAction;
    Require(control.Apply(Action::Pause) && control.Paused(),"pause action");
    Require(!control.Step() && control.Beat()==10,"playback pause");
    for (int level:{-13,15,0}) {
        control.Speed(level);
        Require(control.Speed()==std::clamp(level,-10,10),"playback speed");
    }
    Require(control.Apply(Action::SpeedUp) && control.Speed()==1 &&
            control.Apply(Action::SpeedDown) && !control.Speed(),"speed actions");
    Require(control.Apply(Action::Pause) && !control.Paused(),"resume action");
    while (control.Step()) {}
    Require(control.Finished() && !control.Step() && control.Beat()==control.TotalBeats(),"replay end");
    if (control.TotalBeats()>=400) CheckWorld(s);
    Require(!control.EndRequested() && !control.Apply(Action::Pause) &&
            control.Apply(Action::End) && control.EndRequested(),"replay close");
}
} // namespace playreplay

int main(int argc,char** argv) {
    using namespace Moho;
    using namespace playreplay;
    const bool full=argc==5 && std::string(argv[1])=="--game";
    if (full) { --argc; ++argv; }
    if (argc!=4) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        UserUnit::RegisterReflection();
        // The original player uses the recording title as the terrain path.
        // For cross-engine checks, mount the same full PC game at both ends.
        std::unique_ptr<StockGameData> game;
        std::string archives;
        if (full) {
            game=std::make_unique<StockGameData>(argv[1]);
            archives=std::string(argv[1])+"/gamedata";
            argv[1]=archives.data();
        }
        const auto instances=[] {
            return std::array<long long,8>{Entity::InstanceCount(),ActiveUnitInstances(),
                ActivePropInstances(),Projectile::InstanceCount(),CDecalHandle::InstanceCount(),
                CUnitCommand::InstanceCount(),CAiBrain::InstanceCount(),CScriptObject::InstanceCount()};
        };
        auto before=instances();
        int result=0;
        std::string mode=argv[2];
        if (mode=="record" || mode=="multi") {
            stockskirmish::Match match;
            if (mode=="multi") {
                match.sides.push_back({"ARMY_3",3,2,6,"Normal"});
                match.settings["GameSpeed"]="adjustable";
                match.settings["FogOfWar"]="explored";
            }
            stockreplay::Recorder record;
            result=stocksave::Run(true,[&](Sim& sim,freshproduction::LocalClient& client,
                                           stocksave::Session&) { Record(sim,client,record,argv[3]); },
                                  argv[1],nullptr,nullptr,nullptr,&match,
                                  [&](LaunchInfoNew& info){ Require(record.Capture(info,match.Base()+".scmap"),"capture"); });
        } else if (mode=="menu" || mode=="menufail" || mode=="noteam") {
            result=stockrecord::Record(argv[1],*argv[3]?argv[3]:nullptr,mode=="menufail",Inspect,mode=="noteam");
        } else if (mode=="rules") {
            result=stockrecord::Record(argv[1],argv[3],false,Inspect,false,true);
        } else if (mode=="playrules") {
            result=stockreplay::Run(argv[3],[](Sim& sim,freshproduction::LocalClient& client,
                                               stockreplay::Playback& control) {
                stockrecord::CheckRuleSelection(sim);
                Replay(sim,client,control);
            },argv[1]);
        } else if (mode=="teamgame" || mode=="teamwatch") {
            result=TeamGame(argv[1],argv[3],mode=="teamwatch");
        } else if (mode=="longsave" || mode=="longload") {
            result=LongGame(argv[1],argv[3],mode=="longload");
        } else if (mode=="continuity") {
            result=stockcontinuity::Run(argv[1],Inspect);
        } else if (mode=="manage") {
            stockfiles::Mount mount(argv[1]);
            stockreplay::detail::Title title;
            title.ExerciseChanges(argv[3]);
        } else if (mode=="browse") {
            auto stream=stockreplay::Browse(argv[1],argv[3]);
            if (stream) result=stockreplay::Run(*stream,Watch,argv[1]);
        } else if (mode=="play") result=stockreplay::Run(argv[3],Replay,argv[1]);
        else if (mode=="reject-ending") {
            LocalReplay stream;
            Require(!stream.Open(argv[3]) && !stream.header.mInfo && !stream.beats &&
                    !stream.commands && !stream.initialSync && !stream.MakeClients(),
                    "invalid recording ending accepted");
        } else if (mode=="reject") {
            LocalReplay stream;
            Require(stream.Open(argv[3]) && !stream.Open("Short.SC2Replay") &&
                    !stream.MakeClients() && !stream.Open("Foreign.SC2Replay") &&
                    !stream.Open("BadFrame.SC2Replay"),"invalid replay accepted");
        }
        else return 2;
        Require(instances()==before,"replay lifetime");
        std::puts("released");
        return result;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Stock replay failed at %s\n",e.what());
        return 1;
    }
}
