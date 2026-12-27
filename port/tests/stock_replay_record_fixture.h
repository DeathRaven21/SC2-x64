#pragma once
#include "stock_play_record.h"
#include "stock_replay_frontend.h"
#include "stock_save_session.h"
#include "../src/moho/SkirmishPlayerMenu.h"

namespace stockrecord {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;
using Title=stockreplay::detail::Title;

// The desktop dropdown lists numbered teams. The controller popup also
// offers a dash. Use the supplied HD layout and its real selection row.
inline void ClearTeam(SkirmishMenu& setup) {
    SkirmishPlayerMenuHost host;
    host.controller=true;
    host.skirmish=&setup;
    host.load=[&](const char* alias,const char* name) {
        auto path=ui::ScenePath(name,"",true,1280,720,[](const char* file) {
            return !DISK_GetFileSystem()->Resolve(file).empty();
        });
        return setup.host.load(alias,path.c_str());
    };
    host.remove=setup.host.remove;
    SkirmishPlayerMenu menu(host);
    struct Restore {
        SkirmishPlayerMenu*& current;
        SkirmishPlayerMenu* previous;
        ~Restore() { current=previous; }
    } restore{setup.host.playerOptions,std::exchange(setup.host.playerOptions,&menu)};
    setup.OpenPlayer(0);
    Require(menu.active && menu.selected && menu.selected->selectionIndex==0 &&
            menu.player.mUnknown24==1,"team popup");
    MauiEvent left{};
    left.type=MET_JoystickAnalogMotion;
    left.axis=EMJA_LeftThumbstick;
    left.joystickX=-32767;
    left.sampleX=-1;
    Require(menu.Dispatch(SkirmishPlayerAction::Analog,left) && menu.player.mUnknown24==-1 &&
            menu.menu->Find("value01") && menu.menu->Find("value01")->style.text=="-","unassigned team");
    MauiEvent accept{};
    accept.type=MET_JoystickButtonRelease;
    accept.button=EMJB_A;
    Require(menu.Dispatch(SkirmishPlayerAction::Button,accept) && !menu.active,"confirm team");
    menu.Shutdown();
    GSMPlayerData player;
    Require(setup.ReadPlayer(0,player) && player.mUnknown24==-1 &&
            setup.host.session->TeamCount()==2,"unassigned team in roster");
}

inline std::unique_ptr<SessionLaunch> Queue(Title& title,const char* aiSeat="p2_empty_bg",
                                            bool unassigned=false,const char* mapName="SC2_MP_001") {
    auto& front=title.frontend;
    front.setupHost.startPreload=[](const auto&) {};
    front.setupHost.random=[](int n) { return n?1%n:0; };
    front.sessionHost.random=[] { return 123u; };
    front.sessionHost.ticks=[] { return std::int64_t(20); };
    front.services.elapsedTicks=[] { return 1234u; };
    Require(front.Initialize(),"recording title");
    auto& click=title.controls;
    click.Click(*front.main.menu,"rb_skirmish");
    click.Click(*front.main.menu,"rb_creategame");
    auto& setup=front.setup;
    Require(setup.active && setup.loaded && setup.menu,"recording skirmish setup");
    auto& maps=title.maps.Maps();
    auto row=std::find_if(maps.begin(),maps.end(),[mapName](const auto& map) {
        return stockreplay::detail::Upper(map.id)==mapName;
    });
    Require(row!=maps.end() && setup.mapList.element,"recording map row");
    click.Click(*setup.menu,setup.mapList.element->name.c_str(),int(row-maps.begin()));
    Require(setup.map==&*row,"recording map selection");
    click.Click(*setup.menu,aiSeat);
    Require(setup.playerList.element && setup.playerList.Count()>2,"AI choices");
    click.Click(*setup.menu,setup.playerList.element->name.c_str(),2);
    auto* manager=front.front.sessions->Current();
    Require(manager && manager->PlayerCount()==2,"AI seat");
    if (unassigned) ClearTeam(setup);
    click.Click(*setup.menu,"btn_launch");
    for (int i=0;i<240 && !title.launches.Pending();++i) front.Update(1.f/60);
    auto queued=title.launches.Take();
    Require(queued && queued->mManager.get()==manager && queued->mInfo &&
            queued->mInfo->AsNew() && queued->mInfo->AsNew()->mRandomSeed==1234 &&
            queued->mInfo->mArmies.size()==2 && queued->mClients,"PC skirmish countdown");
    front.Shutdown();
    if (title.ui.stack.Find("tutorial_dialog")) title.ui.stack.Remove("tutorial_dialog");
    Require(title.display.scenes.empty() && !title.prefs.HasFile() && !lua_gettop(title.L),
            "private menu launch cleanup");
    return queued;
}

// A virtual location with no assets distinguishes the replay's encoded list
// from an empty default, without installing any additional content.
inline void CheckRuleSelection(Sim& sim) {
    Script(sim.mLua,"assert(__active_mods[1].location=='/mods/replay_empty_test')");
}

// Keep the title VM alive through the last decoder call, as in the player.
inline int Record(const char* data,const char* output,bool collision,
                  const std::function<void(Sim&,const SimFrame&)>& inspect,bool unassigned=false,
                  bool testRules=false) {
    std::unique_ptr<Title> title;
    std::unique_ptr<SessionLaunch> setup;
    {
        stockfiles::Mount files(data);
        title=std::make_unique<Title>();
        setup=Queue(*title,"p2_empty_bg",unassigned);
        if (testRules) {
            auto* L=title->L;
            lua_newtable(L);
            lua_newtable(L);
            lua_pushliteral(L,"/mods/replay_empty_test");
            lua_setfield(L,-2,"location");
            lua_rawseti(L,-2,1);
            setup->mInfo->mScenarioMods=LuaEncode(LuaObject(L,-1));
            lua_pop(L,1);
        }
    }
    using Recorder=stockplay::MatchRecording;
    auto* client=setup->mClients->LocalClient();
    std::printf("record menu %s record %u replay %u clients %u source %u\n",setup->mName.c_str(),
                unsigned(setup->mFlag24),unsigned(setup->mReplay),setup->mClients->ClientCount(),
                client?unsigned(client->mCommandSource):255u);
    Require(Recorder::Eligible(setup.get()) && !Recorder::Eligible(nullptr),"offline recording eligibility");
    setup->mFlag24=false;
    Require(!Recorder::Eligible(setup.get()),"disabled recording");
    setup->mFlag24=true;
    setup->mReplay=true;
    Require(!Recorder::Eligible(setup.get()),"nested replay recording");
    setup->mReplay=false;
    // Exercise both PC extension choices without a live platform client.
    Recorder recording(setup.get(),output,!output);
    Require(std::string(recording.Extension())==(output?".SC2Replay":".SC2ReplayDLC"),
            "recording extension");
    auto play=[&](Sim& sim,freshproduction::LocalClient& local,stocksave::Session& slot) {
        stockworld::Session world(sim,local);
        Require(!slot.Loaded() && !sim.mTick && !local.beat,"fresh menu simulation");
        if (testRules) CheckRuleSelection(sim);
        bool attached=recording.Attach(world);
        if (!attached && !collision) throw std::runtime_error(recording.LastError());
        Require(attached!=collision && recording.Recording()==attached &&
                world.launch.createReplay==attached && setup->mFlag24==attached,
                "recording startup and fallback");
        bool early=attached && !output;
        if (early) Require(!recording.SaveCopy("EmptyBeat.SC2Replay"),"no complete beat");
        world.Prepare("factory={}",[&](const SimFrame& frame) {
            inspect(sim,frame);
            if (early && (local.beat==1 || local.beat==9)) {
                const char* path=local.beat==1?"First.SC2Replay":"Ninth.SC2Replay";
                Require(recording.Beats()==local.beat && recording.SaveCopy(path) &&
                        recording.Recording(),"early complete replay copy");
            }
        });
        Require(local.beat==10 && sim.mTick==10 && !local.AtReplayEnd(),"fresh startup beats");
        Script(world.L,"assert(not SessionIsReplay() and not SessionIsMultiplayer() "
                       "and SessionGetLocalCommandSource()==1)");
        Script(world.L,attached?"assert(SessionIsBeingRecorded())":"assert(not SessionIsBeingRecorded())");
        Require(sim.mArmies.size()==2 && sim.mArmies[1]->GetBrain()->mSkirmish,
                "queued skirmish AI");
        auto* commander=world.receiver.FindUnit({0});
        Require(commander && commander->mQueue,"recorded commander");
        auto goal=commander->mPosition;
        goal.x+=6;
        SUnitCommand move(UNITCOMMAND_Move);
        move.mTarget={STITARGET_Position,{0xf0000000u},goal};
        world.orders.Issue(UserOrderContext::Units{commander},move,true,false);
        for (int i=0;i<90;++i) local.Advance();
        auto p=commander->mPosition;
        Require(local.beat==100 && sim.mTick==100 && std::hypot(p.x-goal.x,p.z-goal.z)<.5f &&
                recording.Beats()==(attached?100u:0u),"recorded command execution");
    };
    int result=stocksave::Run(true,play,data,nullptr,nullptr,nullptr,nullptr,{},setup.get());
    if (result) return result;
    if (collision) {
        Require(!recording.Finish() && !recording.LastError().empty(),"recording collision");
        return 0;
    }
    if (!recording.Finish()) throw std::runtime_error(recording.LastError());
    Require(recording.Finish() && !recording.Recording(),"recording finalization");
    const char* saved=testRules?"RulesCopy.SC2Replay":unassigned?"NoTeamCopy.SC2Replay":
                      output?"MenuCopy.SC2Replay":"Manual.SC2Replay";
    Require(recording.SaveCopy(saved) && !recording.SaveCopy(saved) &&
            !recording.SaveCopy("Taken.SC2Replay") && !recording.SaveCopy("../outside.SC2Replay"),
            "private Save Replay copy");
    if (!output) {
        auto named=std::string("Manual DLC")+recording.Extension();
        Require(recording.SaveCopy(named.c_str()) && !recording.SaveCopy(named.c_str()) &&
                recording.SaveLast()=="LastGame.SC2ReplayDLC" &&
                recording.SaveLast()=="LastGame_1.SC2ReplayDLC","DLC result and automatic copies");
    }
    LocalReplay parsed;
    Require(parsed.Open(saved) && parsed.header.mName==setup->mName &&
            parsed.header.mInfo->mRandomSeed==1234 && parsed.header.mInfo->mTeamInfo.size()==2 &&
            parsed.beats==100 && parsed.commands,"menu replay launch fields");
    if (unassigned) {
        auto& info=*parsed.header.mInfo;
        auto owner=LuaDecode(info.mTeamInfo[0],title->L);
        bool ai=false;
        auto match=stockreplay::detail::Describe(info,ai);
        Require(stockreplay::detail::Number(owner,"Team")==0 && ai && match.sides[0].team==-1 &&
                match.sides[1].team==2,"unassigned team on replay wire");
        bool rejected=false;
        try { match.Validate(ai); } catch (const std::runtime_error&) { rejected=true; }
        Require(rejected,"direct launch still requires numbered teams");
        match.sides[0].team=0;
        match.ValidateSeats(true);
        rejected=false;
        try { match.Validate(ai); } catch (const std::runtime_error&) { rejected=true; }
        Require(rejected,"manual team selection still requires a numbered team");
        for (int invalid:{-2,9}) {
            match.sides[0].team=invalid;
            rejected=false;
            try { match.ValidateSeats(true); } catch (const std::runtime_error&) { rejected=true; }
            Require(rejected,"invalid replay team");
        }
    }
    std::printf("queued skirmish replay saved %s beats %u commands %u\n",saved,parsed.beats,parsed.commands);
    return 0;
}
} // namespace stockrecord
