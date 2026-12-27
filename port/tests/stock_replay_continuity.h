#pragma once
#include "stock_play_clock.h"
#include "stock_play_pause.h"
#include "stock_play_result_notice.h"
#include "stock_play_setup.h"
#include "stock_replay_controls.h"
#include "stock_replay_record_fixture.h"
#include "stock_unit_text.h"
#include "../src/moho/UserPanel.h"
#include "../src/moho/UISessionLua.h"

namespace stockcontinuity {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;
using Title=stockrecord::Title;
using World=stockworld::Session;
using Inspect=std::function<void(Sim&,const SimFrame&)>;
constexpr unsigned pauseAt=635;
constexpr unsigned orderAt=pauseAt+92;

// Keep the same WorldCamera used by the stock unittext.lua OnFrame.
struct ReplayInput {
    struct Host { HWND window=nullptr;bool quit=false; } host;
    struct View {
        const STIMap& map;
        CameraImpl controller{map.Width(),map.Height()};
        void Focus(float x,float z,float distance) {
            gpg::Vector3 p{x,map.SurfaceHeight(x,z),z};
            ConfigureWorldCamera(controller,map,{0,0},{float(terrainframe::width),float(terrainframe::height)},
                                 &p,distance);
        }
    } view;
    stockplay::PlayerControls<Host,View> controls;
    explicit ReplayInput(World& world) : view{*world.sim.mMap},controls{host,world,view} {
        view.Focus(world.initialFocus.x,world.initialFocus.z,55);
        controls.BindKeys();
        world.frameServices.cameras=&CameraList::Get();
    }
    void DestroySelected() {
        controls.Key(VK_CONTROL,true,0);
        controls.Key('K',true,0);
        controls.Key('K',false,0);
        controls.Key(VK_CONTROL,false,0);
    }
};

inline void Roster(World& world) {
    // The lobby slots are one and six. The stock random-start option
    // resolves them to map starts three and two in this seeded game.
    Script(world.L,R"lua(
        local info=GetArmiesTable()
        local a=info.armiesTable
        assert(info.numArmies==2)
        assert(a[1].name=='ARMY_3' and a[1].nickname=='Player' and a[1].faction==1)
        assert(a[2].name=='ARMY_2' and a[2].nickname=='Arnold' and a[2].faction==2)
    )lua");
    auto* brain=world.sim.mArmies.at(1)->GetBrain();
    Require(brain && brain->mSkirmish,"recorded skirmish AI");
}

inline unsigned Record(const char* data,const Inspect& inspect) {
    std::unique_ptr<Title> title;
    std::unique_ptr<SessionLaunch> queued;
    {
        stockfiles::Mount files(data);
        title=std::make_unique<Title>();
        queued=stockrecord::Queue(*title,"p6_empty_bg",false,"SC2_MP_002");
    }
    stockplay::MatchRecording recording(queued.get());
    auto play=[&](Sim& sim,freshproduction::LocalClient& local,stocksave::Session& slot) {
        World s(sim,local,&title->prefs);
        s.launch.manager=slot.SkirmishManager();
        Require(recording.Attach(s) && recording.Recording(),"late recording");
        UIFocusBindings focus(s.groups,s.orders);
        UISessionBindings roster(s.groups,s.orders);
        stockplay::PlayerLayers layers;
        s.Prepare("",[&](const SimFrame& f) { inspect(sim,f); },nullptr,[&](lua_State* L) {
            layers.InitializeSkirmish(L);
            stockplay::ResultNotice::Prepare(L);
        });
        ReplayInput input(s);
        UserPanel panels(s.L,s.orders);
        panels.AttachUnits();
        stockplay::PlayerUnitText text(s);
        text.Bind(*layers.frame,false);
        stockplay::ResultNotice notice;
        notice.Bind(s,*title,*queued);
        Roster(s);
        for (unsigned n=10;n<pauseAt;++n) local.Advance();
        bool paused=false;
        stockplay::PlayerPause owner{s,paused};
        stockplay::LocalClock clock;
        float fraction=1;
        auto tick=[&](double dt) { clock.Update(s,paused,dt,fraction,[&] { local.Advance(); }); };
        Script(s.L,"SessionTogglePause() assert(SessionIsPaused())");
        tick(.2);
        auto* commander=s.receiver.FindUnit({0});
        Require(commander && commander->mQueue,"late commander");
        auto goal=commander->mPosition;
        goal.x+=6;
        SUnitCommand cmd(UNITCOMMAND_Move);
        cmd.mTarget={STITARGET_Position,{0xf0000000u},goal};
        s.orders.Issue(UserOrderContext::Units{commander},cmd,true,false);
        tick(.26);
        Require(local.beat==pauseAt+2 && sim.mTick==int(pauseAt) && sim.mPausedBy==0,"queued paused move");
        Script(s.L,"SessionTogglePause() assert(not SessionIsPaused())");
        tick(.26);
        for (unsigned n=pauseAt+3;n<orderAt;++n) local.Advance();
        UserSelection selection;
        selection.try_emplace(commander,commander);
        s.orders.Select(selection,true);
        input.DestroySelected();
        for (unsigned n=0;n<500 && !s.receiver.stopped;++n) {
            local.Advance();
            panels.AttachUnits();
            layers.frame->OnFrame(.1f);
            notice.Update(s);
        }
        Require(s.receiver.stopped && notice.lastMusic=="SC2/MUSIC/MP/Lose" && recording.Beats()==local.beat,
                "recorded defeat");
        Require(recording.SaveCopy("Late.SC2Replay"),"manual late replay");
    };
    Require(!stocksave::Run(true,play,data,nullptr,nullptr,nullptr,nullptr,{},queued.get()) &&
            recording.Finish() && recording.SaveLast()=="LastGame.SC2Replay","automatic late replay");
    return recording.Beats();
}

inline void Review(const char* data,const Inspect& inspect,unsigned beats,int focus) {
    std::unique_ptr<LocalReplay> stream;
    std::unique_ptr<Title> title;
    {
        stockfiles::Mount files(data);
        title=std::make_unique<Title>();
        auto& front=title->frontend;
        Require(front.Initialize(),"reopen title");
        title->controls.Click(*front.main.menu,"rb_extras");
        title->controls.Click(*front.main.menu,"rb_replays");
        title->Select(focus<0?"LastGame":"Late");
        stream=title->files.TakeReplay();
        Require(stream && !title->files.TakeReplay() && !title->launches.Pending(),"browser selection");
        front.Shutdown();
        if (title->ui.stack.Find("tutorial_dialog")) title->ui.stack.Remove("tutorial_dialog");
        Require(title->display.scenes.empty() && !title->prefs.HasFile(),"title cleanup");
    }
    const auto reports=(beats+49)/50;
    Require(stream->beats==beats && stream->initialSync &&
            stream->commands==4+reports && stream->header.mInfo &&
            stream->header.mInfo->mRandomSeed==1234,
            "late replay metadata");
    std::printf("selected replay %s focus %d\n",stream->header.mName.c_str(),focus);
    auto watch=[&](Sim& sim,freshproduction::LocalClient& local,stockreplay::Playback& playback) {
        stockplay::Launch recovered;
        recovered.Recover(playback.Match());
        Require(stockreplay::detail::Upper(recovered.match.id)=="SC2_MP_002" &&
                recovered.start==3 && recovered.enemyStart==2,"non-default replay starts");
        World s(sim,local,&title->prefs);
        stockreplay::Controller viewer(s,playback);
        UISessionBindings roster(s.groups,s.orders);
        stockplay::PlayerLayers layers;
        s.Prepare("",[&](const SimFrame& f) { viewer.Observe(f);inspect(sim,f); },nullptr,[&](lua_State* L) {
            layers.InitializeSkirmish(L);
            stockplay::ResultNotice::Prepare(L);
        });
        ReplayInput input(s);
        UserPanel panels(s.L,s.orders);
        panels.AttachUnits();
        stockplay::PlayerUnitText text(s);
        text.Bind(*layers.frame,false);
        stockplay::ResultNotice::BindReplay(s,*title);
        Roster(s);
        BasicBDFLoadInterface io;
        gpg::Bdf bdf(io);
        auto key=ui::ScenePath("hud_replay");
        auto path=DISK_GetFileSystem()->Resolve(key.c_str());
        ui::Scene scene;
        Require(!path.empty(),"find replay control scene");
        Require(DISK_LoadBdf(bdf,path.c_str())==gpg::Bdf::Ok,"read replay control scene");
        Require(scene.Load(bdf,1280,720),"decode replay control scene");
        Require(viewer.hud.Initialize(std::move(scene)),"bind replay control buttons");
        viewer.Refresh();
        Script(s.L,"assert(SessionIsReplay() and IsObserver() and GetFocusArmy()==-1) "
                   "assert(not pcall(import,'/lua/ui/game/confirmunitdestroy.lua')) SetGameSpeed(10)");
        Require(viewer.Focus(1),"watch AI");
        for (unsigned i=0;i<(pauseAt-10)/10;++i) viewer.Update(.1);
        Require(local.beat==630 && viewer.Speed()==10 && s.receiver.FocusArmy()==1,"accelerated replay");
        Script(s.L,"SetGameSpeed(0)");
        for (unsigned i=0;i<6;++i) viewer.Update(.1);
        Require(sim.mPausedBy==0 && !viewer.Paused(),"recorded pause");
        Script(s.L,"SessionTogglePause() assert(SessionIsPaused())");
        viewer.Update(1.);
        Require(local.beat==pauseAt+1 && sim.mTick==int(pauseAt) && viewer.Paused(),"viewer pause");
        Script(s.L,"SessionTogglePause() assert(not SessionIsPaused())");
        Require(viewer.Focus(0),"focus on paused command");
        viewer.Update(.1);
        viewer.Update(.1);
        Require(sim.mPausedBy==-1 && sim.mTick==int(pauseAt)+1 && s.receiver.FocusArmy()==0,
                "resume recorded game");
        if (focus!=0) Require(viewer.Focus(focus),"observation target");
        bool countdown=false,notice=false;
        for (unsigned i=0;i<beats && !viewer.Finished();++i) {
            viewer.Update(.1);
            panels.AttachUnits();
            text.Advance(.1f);
            if (local.beat<=orderAt) continue;
            std::vector<std::string> outcomes;
            for (auto* child:layers.frame->mChildren) {
                auto* item=dynamic_cast<CMauiText*>(child);
                if (!item || item->mHidden) continue;
                if (item->mRenderPass==text.pass) countdown|=item->GetText()=="5";
                else if (item->mRenderPass==stockplay::MauiLayers::campaign) outcomes.push_back(item->GetText());
            }
            if (notice || outcomes.size()!=2) continue;
            auto loser=focus==0?LOC(title->L,"<LOC GAMERESULT_0001>You have been defeated!"):
                               "Player "+LOC(title->L,"<LOC usersync_0002>has been defeated!");
            auto winner=focus==1?LOC(title->L,"<LOC GAMERESULT_0000>Victory!"):
                                "Arnold "+LOC(title->L,"<LOC usersync_0001>wins!");
            std::printf("replay focus %d outcomes %s | %s countdown %d\n",focus,
                        outcomes[0].c_str(),outcomes[1].c_str(),int(countdown));
            Require(outcomes[0]==loser && outcomes[1]==winner,"localized replay outcomes");
            notice=true;
        }
        Script(s.L,"assert(playerSync.results[1]=='defeat' and playerSync.results[2]=='victory')");
        Script(s.L,focus<0?"assert(not playerSync.resultMusic)":
                   focus==0?"assert(playerSync.resultMusic=='SC2/MUSIC/MP/Lose')":
                            "assert(playerSync.resultMusic=='SC2/MUSIC/MP/Win')");
        Require(notice && countdown==(focus==0) && viewer.Finished() && viewer.hud.Finished() &&
                !playback.Step() && local.beat==beats && s.db.mSource==255,"late replay boundary");
        auto* end=viewer.hud.Find("b_end_lit");
        Require(end && end->visible && end->enabled,"finished button");
        int x=(end->rect.x0+end->rect.x1)/2,y=(end->rect.y0+end->rect.y1)/2;
        Require(viewer.Button(true,x,y) && viewer.Button(false,x,y) && viewer.ReturnToTitle() &&
                !lua_gettop(s.L) && !lua_gettop(sim.mLua),"leave completed replay");
    };
    Require(!stockreplay::Run(*stream,watch,data),"replay playback");
}

inline int Run(const char* data,const Inspect& inspect) {
    namespace fs=std::filesystem;
    Require(fs::is_directory("profile") && fs::is_regular_file("Taken.SC2Replay") &&
            !fs::exists("LastGame.SC2Replay") && !fs::exists("Late.SC2Replay"),
            "run check_stockreplaycontinuity.py in a fresh private root");
    auto n=Record(data,inspect);
    std::printf("recorded MP002 title skirmish %u beats\n",n);
    Review(data,inspect,n,-1);
    Review(data,inspect,n,0);
    Review(data,inspect,n,1);
    std::printf("late replay compared %u beats\n",n);
    return 0;
}
} // namespace stockcontinuity
