// Launch and save from the PC title. Every later case starts a fresh
// process so no result can borrow the original SessionLaunch or manager.
#include "stock_replay_record_fixture.h"
#include "stock_play_cinematic.h"
#include "stock_play_skirmish_results.h"
#include "stock_play_result_notice.h"

namespace {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;
using stockrecord::Title;
using Results=stockplay::SkirmishResults;
using Change=stockplay::SessionChange;

std::string Choose(Title& title,const std::string& stem) {
    auto& front=title.frontend;
    Require(front.Initialize(),"open skirmish title");
    auto& controls=title.controls;
    controls.Click(*front.main.menu,"rb_skirmish");
    controls.Click(*front.main.menu,"rb_loadsavedgame");
    auto& rows=controls.Rows();
    auto it=std::find(rows.items.begin(),rows.items.end(),stem);
    Require(it!=rows.items.end(),"saved skirmish row");
    controls.Click(*title.files.Current(),"lb_manager",int(it-rows.items.begin()));
    controls.Click(*title.files.Current(),"b_01");
    auto file=title.files.TakeLoad();
    Require(file==stem+".sav" && !title.launches.Pending(),"title did not select the save");
    front.Shutdown();
    if (title.ui.stack.Find("tutorial_dialog")) title.ui.stack.Remove("tutorial_dialog");
    Require(title.display.scenes.empty(),"title scenes retained");
    return file;
}

void ConfirmQuit(Title& title,ui::GamePauseHost& pause,Results& results) {
    ui::GamePauseMenu menu(pause);
    std::function<void()> accept;
    pause.dialog=[&](const DialogRequest& request) {
        Require(request.labels[0] && request.labels[1] && request.pause,"exit prompt");
        accept=request.callbacks[0];
    };
    Require(menu.Initialize(),"pause menu");
    menu.Show(true);
    stockfiles::Controls controls{title.ui,title.display,title.files};
    controls.Click(*menu.Panel(),"b_quit");
    Require(accept && !results.Visible(),"not confirmed yet");
    accept();
    pause.dialog={};
    Require(results.Visible(),"quit presented no results");
}

void CheckManager(stocksave::Session& slot,const GameSessionManager& manager) {
    auto& record=slot.Manager();
    auto& game=record.mGame;
    Require(record.mPresent && record.mIndex==0 && !slot.Campaign() && manager.Active() &&
            manager.LocalPlayer().mUnknown10==record.mIndex && manager.PlayerCount()==2 &&
            game.mPlayers.size()==2 && game.mUnknown84=="SingleplayerGame" &&
            game.mUnknown48=="sc2_mp_001" && game.mUnknownBC==1234 &&
            game.mUnknown64=="/maps/sc2_mp_001/sc2_mp_001_scenario.lua","saved manager fields");
    GSMPlayerData missing;
    Require(!manager.ReadSlot(1,missing) && !manager.ReadSlot(2,missing),"sparse lobby seats");
    for (unsigned i=0;i<2;++i) {
        GSMPlayerData data;
        Require(manager.ReadSlot(static_cast<unsigned char>(i?3:0),data) &&
                data.mUnknown10==(i?100u:0u) && data.mUnknown14==int(i) &&
                data.mUnknown1C==int(i) && data.mUnknown24==int(i)+1 && data.mUnknown29==i &&
                data.mUnknown40==(i?"Arnold":"Player"),"serialized lobby identity");
    }
}

void ValidateSummary(Results& results,stockworld::Session& world,bool won) {
    auto& menu=results.Summary();
    Require(menu.Visible() && menu.populated && menu.players.size()==2 && menu.winners.size()==1 &&
            menu.losers.size()==1 && menu.localWon==won && !results.Find("btn_savereplay")->enabled,
            "restored summary and recording eligibility");
    Require(results.Find("label_title")->style.text=="SUMMARY" &&
            !results.Find("label_mapname")->style.text.empty(),"map and title");
    auto shown=[&](const char* name,const char* team,const SummaryPlayer& row) {
        auto* label=results.Find(name);
        auto* number=results.Find(team);
        Require(label && label->style.text==row.name && number &&
                number->style.text==std::to_string(row.team),"PC summary name and team");
    };
    shown("p1_name","p1_team",*menu.winners.front());
    shown("p8_name","p8_team",*menu.losers.front());
    auto sync=world.receiver.CopyArmyScores();
    for (unsigned i=0;i<2;++i) {
        auto& row=menu.byArmy.at(i);
        // Populate uses ReadSlot(army index). The second army has no
        // matching seat. RefreshPlayers updates the team and name only.
        Require(row.counters && row.name==(i?"Arnold":"Player") && row.slot==(i?~0u:0u) &&
                row.team==int(i)+1 && row.colorIndex==int(i) && row.factionIndex==i &&
                row.counters->at("TotalScore")==sync.at(i).at("TotalScore"),"restored score source");
    }
    std::printf("restored rows %s %.2f %s %.2f\n",menu.byArmy.at(0).name.c_str(),
                sync.at(0).at("TotalScore"),menu.byArmy.at(1).name.c_str(),sync.at(1).at("TotalScore"));
    auto* button=results.Find("btn_quit");
    Require(button && button->visible && button->enabled,"exit from summary");
    auto point=MAKELPARAM((button->rect.x0+button->rect.x1)/2,(button->rect.y0+button->rect.y1)/2);
    for (auto type:{WM_MOUSEMOVE,WM_LBUTTONDOWN,WM_LBUTTONUP})
        Require(results.Input(type,0,point),"quit click");
}

int Run(const char* data,const std::string& mode) {
    Require(std::filesystem::is_directory("profile") && std::filesystem::is_regular_file("Taken.SC2Replay"),
            "run the isolated check_stockloadedresults.py fixture");
    const bool save=mode=="save",legacy=mode=="legacy" || mode=="bare";
    const bool win=mode=="victory",early=mode=="quick",resave=mode=="resave";
    std::unique_ptr<Title> title;
    std::unique_ptr<SessionLaunch> opening;
    std::string file;
    {
        stockfiles::Mount mounted(data);
        title=std::make_unique<Title>();
        // Leave rows two and three empty. The AI in seat four is army 1.
        if (save) opening=stockrecord::Queue(*title,"p4_empty_bg");
        else if (mode!="bare") file=Choose(*title,legacy?"Legacy":mode=="defeat"?"Again":"Opening");
    }
    auto play=[&](Sim& sim,freshproduction::LocalClient& local,stocksave::Session& slot) {
        auto before=title->ui.actions.Size();
        stockworld::Session world(sim,local);
        auto manager=slot.SkirmishManager();
        if (legacy) {
            Require(!slot.Manager().mPresent && !manager && !Results::Restore(world,*title,slot),
                    "managerless slot was given a synthetic roster");
            world.Prepare("factory={}");
            slot.Restore(world);
            if (mode=="bare") Require(slot.Save("Legacy.sav",world),"save standalone match");
            else Require(slot.Loaded() && sim.mTick==10,"legacy slot startup");
            return;
        }
        Require(manager!=nullptr,"lost manager");
        CheckManager(slot,*manager);
        if (save) {
            Require(!slot.Loaded() && manager==opening->mManager,"owner during fresh game");
            world.Prepare("factory={}");
            for (int i=0;i<90;++i) local.Advance();
            Require(sim.mTick==100 && slot.Save("Opening.sav",world),"save from skirmish manager");
            return;
        }
        Require(slot.Loaded() && !opening && !dynamic_cast<SCGameSessionManager*>(manager.get()) &&
                manager->Listeners(GameSessionManager::Event::GameEnded).empty(),"expected loaded base manager");
        UIFocusBindings focus(world.groups,world.orders);
        stockplay::PlayerLayers layers;
        ui::GamePauseHost pause(title->ui);
        auto results=Results::Restore(world,*title,slot);
        Require(results && &results->ActiveManager()==manager.get() && manager->SessionState()==2 &&
                manager->Listeners(GameSessionManager::Event::GameEnded).size()==2,"prepared listener ownership");
        auto ended=std::make_shared<int>();
        manager->AddListener(GameSessionManager::Event::GameEnded,[ended](const auto&){++*ended;return true;});
        results->BindPause(pause);
        Require(pause.current()==manager.get(),"pause owner");
        world.Prepare("factory={}",{},nullptr,[&](lua_State* L) {
            layers.InitializeSkirmish(L);
            stockplay::ResultNotice::Prepare(L);
        });
        slot.Restore(world);
        stockplay::ResultNotice notice;
        notice.Bind(world,*title,results->ActiveManager());
        Script(world.L,"assert(not SessionIsBeingRecorded() and not SessionIsReplay())");
        const int start=sim.mTick;
        Require(start==(mode=="defeat"?190:100) && !local.beat && !results->Visible(),
                "first restored publication");
        Change change;
        auto step=[&] {
            local.Advance();
            notice.Update(world);
            results->Update();
        };
        if (early || resave) {
            if (resave) {
                for (int i=0;i<90;++i) step();
                Require(sim.mTick==190 && slot.Save("Again.sav",world) && !slot.Save("Opening.sav",world),
                        "resave with the restored owner");
            }
            ConfirmQuit(*title,pause,*results);
            Require(!*ended && !sim.mStopped && !results->Change(change),"confirmed quit direct exit");
        } else {
            if (win) Script(sim.mLua,"ArmyBrains[2]:GetListOfUnits(categories.COMMAND,false)[1]:Kill()");
            while (sim.mTick<16000 && !sim.mStopped) {
                step();
                if (!sim.mStopped) Require(!results->Visible(),"summary before the final frame");
            }
            results->Update();
            Require(*ended==1 && sim.mStopped && world.receiver.stopped && results->Visible() &&
                    !results->Change(change),"one game-end dispatch");
            Require(notice.lastMusic==(win?"SC2/MUSIC/MP/Win":"SC2/MUSIC/MP/Lose") &&
                    layers.frame->mChildren.size()==2,"restored notifications");
            auto* ai=dynamic_cast<CMauiText*>(layers.frame->mChildren[win?0:1]);
            Require(ai && ai->GetText().find("Arnold")!=std::string::npos,"AI notice by army");
            std::printf("AI notice %s\n",ai->GetText().c_str());
        }
        std::printf("mode %s restored %d tick %d ended %d scores %zu cue %s\n",mode.c_str(),start,sim.mTick,
                    *ended,world.receiver.ArmyScores().size(),notice.lastMusic.c_str());
        if (early) {
            Require(world.receiver.ArmyScores().empty() && results->Find("b_1_1") &&
                    !results->Summary().Visible(),"scoreless fallback on restored frame");
            results->Input(WM_KEYDOWN,VK_RETURN,0);
        } else ValidateSummary(*results,world,win);
        Require(!results->Visible() && results->Change(change) && change.kind==Change::Kind::Lobby,
                "return to title");
        results.reset();
        Require(!pause.current && !pause.summary && !world.frameServices.endManager &&
                !lua_gettop(world.L) && !lua_gettop(title->L) && !lua_gettop(sim.mLua) &&
                title->ui.actions.Size()==before && title->display.scenes.empty() && !title->prefs.HasFile(),
                "restored result cleanup");
    };
    auto status=stocksave::Run(true,play,data,nullptr,nullptr,file.empty()?nullptr:file.c_str(),
                               nullptr,{},opening.get());
    Require(!status,"loaded result session");
    std::printf("released loaded results %s\n",mode.c_str());
    return status;
}
} // namespace

int main(int argc,char** argv) {
    if (argc!=3) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try { return Run(argv[1],argv[2]); }
    catch (std::exception& e) {
        std::fprintf(stderr,"stockloadedresults: %s\n",e.what());
        return 1;
    }
}
