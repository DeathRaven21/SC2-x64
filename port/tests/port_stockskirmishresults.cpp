// Offline PC menu → MP001 plus AI → the real game-end listener and replay file panel.
#include "stock_replay_record_fixture.h"
#include "stock_play_skirmish_results.h"
#include "../src/moho/SceneRender.h"

namespace {
using namespace Moho;
using stockskirmish::Require;
using stockrecord::Title;
using Results=stockplay::SkirmishResults;
using Change=stockplay::SessionChange;

void Click(Results& view,const char* key) {
    auto* target=view.Find(key);
    if (!target || !target->visible || !target->enabled)
        throw std::runtime_error(std::string("unavailable results control ")+key);
    int x=(target->rect.x0+target->rect.x1)/2,y=(target->rect.y0+target->rect.y1)/2;
    auto* child=view.Current()->Pick(x,y,false);
    while (child && child!=target) child=static_cast<ui::Element*>(child->parent);
    if (child!=target) throw std::runtime_error(std::string("blocked results control ")+key);
    for (auto type:{WM_MOUSEMOVE,WM_LBUTTONDOWN,WM_LBUTTONUP})
        Require(view.Input(type,0,MAKELPARAM(x,y)),"results pointer");
    view.Update();
}

void Quit(Title& title,ui::GamePauseHost& pause,Results& view) {
    ui::GamePauseMenu menu(pause);
    std::function<void()> accept;
    pause.dialog=[&](const DialogRequest& request) {
        Require(request.pause && request.labels[0] && request.labels[1],"end-game confirmation");
        accept=request.callbacks[0];
    };
    Require(menu.Initialize(),"pause panel");
    menu.Show(true);
    auto* quit=menu.Panel()->Find("b_quit");
    Require(quit && quit->enabled && quit->visible,"pause quit");
    MauiEvent event;
    event.keyCode=1;
    event.x=float(quit->rect.x0+quit->rect.x1)*.5f;
    event.y=float(quit->rect.y0+quit->rect.y1)*.5f;
    for (auto type:{MET_ButtonPress,MET_ButtonRelease}) {
        event.type=type;
        title.ui.ticks.Dispatch(*quit,event);
    }
    Require(accept && !view.Visible(),"no summary before confirmation");
    accept();
    pause.dialog={};
    view.Update();
    Require(view.Visible(),"confirmed quit");
}

void Replay(Results& view,stockplay::MatchRecording& recording,SessionLaunch& pending,bool quit) {
    auto input=[&](const std::string& text) {
        for (char c:text) Require(view.Input(WM_CHAR,c,0),"input replay text");
        Require(view.Find("edit_name")->style.text==text,"replay edit");
    };
    Click(view,"btn_savereplay");
    Require(view.Find("edit_name")->visible && !view.Find("b_02")->enabled,"private replay panel");
    Click(view,"b_01");
    Require(view.LastSaved().empty() && view.Find("b_1_1"),"reject empty name");
    Click(view,"b_1_1");
    input("Taken");
    Click(view,"b_01");
    Require(view.LastSaved().empty() && view.Find("b_1_1"),"preserve existing replay");
    Click(view,"b_1_1");
    for (int i=0;i<5;++i) view.Input(WM_CHAR,VK_BACK,0);
    std::string stem=quit?"Early":"Match";
    input(stem);
    Click(view,"b_01");
    Require(view.LastSaved()==stem+".SC2Replay" && view.Find("btn_quit"),"save and return to summary");
    LocalReplay parsed;
    Require(parsed.Open(view.LastSaved()) && parsed.header.mName==pending.mName &&
            parsed.header.mInfo->mTeamInfo.size()==2 && parsed.beats==recording.Beats(),
            "complete match replay");
    Click(view,"btn_savereplay");
    Click(view,"b_03");
    Require(view.Find("btn_quit"),"cancel replay panel");
    std::printf("saved %s beats %u commands %u\n",view.LastSaved().c_str(),parsed.beats,parsed.commands);
}

int Run(const char* data,const std::string& mode) {
    stockplay::SkirmishResultsLaunch launch;
    Require(std::filesystem::is_directory("profile") && std::filesystem::is_regular_file("Taken.SC2Replay"),
            "run the private check_stockskirmishresults.py fixture");
    std::unique_ptr<Title> title;
    std::unique_ptr<SessionLaunch> pending;
    {
        stockfiles::Mount files(data);
        title=std::make_unique<Title>();
        launch.Prepare(title->frontend);
        pending=stockrecord::Queue(*title);
    }
    // The controlled victory fixture removes only the opposing ACU. This
    // test action isn't in the wire stream, so don't offer replay saving.
    const bool won=mode=="victory";
    if (won) pending->mFlag24=false;
    stockplay::MatchRecording recording(pending.get());
    auto play=[&](Sim& sim,freshproduction::LocalClient& client,stocksave::Session&) {
        stockworld::Session world(sim,client);
        Require(recording.Attach(world),"attach private recorder");
        auto before=title->ui.actions.Size();
        ui::GamePauseHost pause(title->ui);
        Results view(world,*title,*pending,launch,&recording);
        view.BindPause(pause);
        bool victory=false,stopped=false;
        int victoryTick=-1;
        world.Prepare("factory={}",[&](const SimFrame& frame) {
            if (frame.mVictoryStats && !victory) { victory=true; victoryTick=frame.mTick; }
            if (frame.mStopped) stopped=true;
        });
        Change change;
        Require(!view.Visible() && !view.Change(change),"premature summary");
        const bool quit=mode=="quit" || mode=="quick";
        if (!quit) {
            auto& keys=UIKeyMap::Get();
            keys.Clear();
            Require(keys.Initialize(world.L) && draw::SceneRenderSettings::ui,"initial match UI");
            MauiKeyEvent hide{MET_Char,KeycodeMSWToMaui('U'),'U',false,true,false};
            keys.HandleKey(hide,0);
            Require(!draw::SceneRenderSettings::ui && !world.frameServices.uiHidden,"hide before game end");
        }
        if (won) stockskirmish::Script(sim.mLua,R"lua(
            local acu=ArmyBrains[2]:GetListOfUnits(categories.COMMAND,false)
            assert(table.getn(acu)==1)
            acu[1]:Kill()
        )lua");
        if (quit) {
            if (mode=="quit") {
                auto* acu=world.receiver.FindUnit({0});
                Require(acu && acu->mQueue,"local ACU");
                auto target=acu->mPosition;
                target.x+=6;
                SUnitCommand move(UNITCOMMAND_Move);
                move.mTarget={STITARGET_Position,{0xf0000000u},target};
                world.orders.Issue(UserOrderContext::Units{acu},move,true,false);
                for (int i=0;i<190;++i) client.Advance();
            }
            Quit(*title,pause,view);
            Require(!launch.events->gameEnded && !sim.mStopped && !view.Change(change),
                    "confirmed quit did not show the results panel");
        } else {
            while (sim.mTick<16000 && !sim.mStopped) {
                client.Advance();
                view.Update();
                if (!sim.mStopped) Require(!view.Visible(),"result before stop");
            }
            view.Update();
            Require(sim.mStopped && stopped && sim.mOthersEjected && victory && sim.mTick-victoryTick>=150,
                    "no native victory and end-game frames");
            Require(launch.events->gameEnded && !launch.events->pending && view.Visible() &&
                    !view.Change(change),"game-end event");
            stockskirmish::Script(world.L,won?
                "assert(playerSync.results[1]=='victory' and playerSync.results[2]=='defeat')":
                "assert(playerSync.results[1]=='defeat' and playerSync.results[2]=='victory')");
            Require(won || recording.Beats()==unsigned(sim.mTick+1),"terminal replay beat");
            // Exercise the summary owner after the world stops processing keys.
            auto* panel=view.Current();
            const auto tick=sim.mTick;
            Require(panel && panel->visible && !draw::SceneRenderSettings::ui,"hidden summary");
            Require(view.Input(WM_KEYDOWN,VK_CONTROL,0) && view.Input(WM_KEYDOWN,'U',0) &&
                    view.Input(WM_KEYDOWN,'U',1L<<30) && view.Input(WM_KEYUP,'U',0) &&
                    view.Input(WM_KEYUP,VK_CONTROL,0),"summary hotkey messages");
            Require(draw::SceneRenderSettings::ui && view.Current()==panel && sim.mStopped &&
                    world.receiver.stopped && sim.mTick==tick,"restore the same stopped summary");
            std::puts("Ctrl-U restored the stopped summary");
        }
        auto& summary=view.Summary();
        std::printf("mode %s tick %d victory %d scores %zu players %zu localWon %d\n",mode.c_str(),
                    sim.mTick,victoryTick,world.receiver.ArmyScores().size(),summary.players.size(),summary.localWon);
        if (world.receiver.ArmyScores().empty()) {
            Require(quit && view.Find("b_1_1"),"early quit fallback");
            Click(view,"b_1_1");
        } else {
            Require(summary.populated && summary.players.size()==2 && summary.scores.size()==2 &&
                    summary.winners.size()==1 && summary.losers.size()==1,"summary groups");
            if (!quit) Require(summary.localWon==won,"winning army");
            Require(view.Find("label_title")->style.text=="SUMMARY" &&
                    !view.Find("label_mapname")->style.text.empty() &&
                    !view.Find("p1_name")->style.text.empty() && !view.Find("p8_name")->style.text.empty(),
                    "localized map and player rows");
            for (auto* tab:{"units","resources","research","summary"}) {
                Click(view,(std::string("rb_")+tab).c_str());
                Require(view.Find((std::string("g_")+tab).c_str())->visible,"results tab");
            }
            if (won) Require(!view.Find("btn_savereplay")->enabled,"no recorder on victory fixture");
            else Replay(view,recording,*pending,quit);
            Click(view,"btn_quit");
        }
        Require(!view.Visible() && view.Change(change) && change.kind==Change::Kind::Lobby,
                "results exit to title");
        view.Shutdown();
        Require(!launch.services->world && !launch.services->summary && !launch.services->summaryVisible &&
                !launch.services->sessionExit && !pause.current && !pause.summary && !world.frameServices.endManager &&
                title->ui.actions.Size()==before && !title->ui.edits.Current() && title->display.scenes.empty() &&
                !title->prefs.HasFile() && !lua_gettop(title->L) && !lua_gettop(world.L) && !lua_gettop(sim.mLua),
                "release of match, profile and UI hooks");
    };
    auto rc=stocksave::Run(true,play,data,nullptr,nullptr,nullptr,nullptr,{},pending.get());
    Require(!rc && recording.Finish(),"complete recording");
    std::printf("released skirmish results %s\n",mode.c_str());
    return rc;
}
int Play(const char* data) {
    auto watch=[](Sim& sim,freshproduction::LocalClient& client,stockreplay::Playback& control) {
        bool stopped=false;
        client.onFrame=[&](const SimFrame& frame) { stopped=frame.mStopped; };
        while (control.Step()) {}
        client.onFrame={};
        Require(stopped && sim.mStopped && sim.mOthersEjected && control.Beat()==unsigned(sim.mTick+1),
                "terminal frame missing on replay");
        stockskirmish::Script(sim.mLua,
            "assert(ArmyBrains[1]:IsDefeated() and not ArmyBrains[2]:IsDefeated())");
        std::printf("replayed defeat tick %d beats %u\n",sim.mTick,control.Beat());
    };
    return stockreplay::Run("Match.SC2Replay",watch,data);
}
} // namespace

int main(int argc,char** argv) {
    if (argc!=3) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        auto mode=std::string(argv[2]);
        if (mode=="play") return Play(argv[1]);
        if (mode!="victory" && mode!="defeat" && mode!="quick" && mode!="quit") return 2;
        return Run(argv[1],mode);
    }
    catch (const std::exception& e) {
        std::fprintf(stderr,"stockskirmishresults: %s\n",e.what());
        return 1;
    }
}
