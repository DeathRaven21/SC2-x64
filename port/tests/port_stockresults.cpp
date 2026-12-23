#include "stock_frontend_native.h"
#include "scgame_local_driver.h"
#include "MultiplayerResultsMenu.h"
#include "PostGameReport.h"
#include "SCGameSessionServices.h"

namespace {
using namespace Moho;
void Check(bool ok,const char* message) {
    if (!ok) throw std::runtime_error(message);
}
struct Mount {
    Mount() {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto* name:{"lua.old","loc_US.scd","ui.scd","fonts.scd"})
            DISK_GetFileSystem()->AddSearchPath(name,"/",false);
    }
    ~Mount() { DISK_SetFileSystem({}); }
};

struct Match : scgamedisconnect::LocalDriver {
    UserArmy roster[2];
    Match() {
        // Stand in for the completion frame. Both players and the world
        // clock still pass through UserFrameReceiver, as in a local game.
        SimFrame frame;
        frame.mTick=36720;
        frame.mFocusArmy=0;
        frame.mArmyStatsSyncRequested=true;
        for (unsigned i=0;i<2;++i) {
            auto& score=frame.mArmyScores[i];
            score["TotalScore"]=i?250.f:1000.f;
            for (const char* key:ui::PostGameReport::Keys) score[key]=i?72.f:99.f;
        }
        world->Apply(frame);
        view.army=0;
        for (unsigned i=0;i<2;++i) {
            auto& entry=roster[i];
            entry.mConstant.mIndex=i;
            entry.mVariable.mUnknown160=i!=0;
            entry.mVariable.mSets[ALLIANCE_Enemy].Add(1-i);
            world->Player().armies.push_back(&entry);
        }
    }
    ~Match() { world->Player().armies.clear(); }
};

struct Test : stockfrontend::Context {
    FrontendSkirmish frontend{ui,exit,prefs,L,maps,launches};
    std::shared_ptr<SCGameSessionServices> services=MultiplayerResultsMenu::Prepare(frontend);
    std::vector<std::string> commands;
    ui::ListBox::Font rows{18.f,0,{}};
    std::string map;
    Test() {
        ui.ticks.clock=[] { return 1.; };
        ui.builtins.execute=[this](const char* text) { commands.emplace_back(text); };
        frontend.host.reverb=[](const char*) {};
        frontend.host.play=[](const char*,SoundHandle&) {};
        frontend.setupHost.random=[](int n) { return n?1%n:0; };
        frontend.sessionHost.random=[] { return 123u; };
        frontend.sessionHost.ticks=[] { return std::int64_t(20); };
        frontend.services.elapsedTicks=[] { return 1234u; };
        services->sessionExit=&exit;
    }
    void Click(ui::Scene& scene,const char* name,bool launched=false,int row=-1) {
        auto* e=scene.Find(name);
        if (!e || !e->visible || !e->enabled) throw std::runtime_error(std::string("Unavailable ")+name);
        MauiEvent event;
        event.keyCode=1;
        event.x=float(e->rect.x0+e->rect.x1)/2;
        event.y=float(e->rect.y0+e->rect.y1)/2;
        if (row>=0) {
            auto& list=frontend.setup.playerList;
            Check(list.element==e && row<list.Count(),"missing AI slot");
            list.font=&rows;
            list.EnsureVisible(unsigned(row));
            event.x=float(e->rect.x0+6);
            event.y=float(e->rect.y0)+(row-int(list.first)+.5f)*rows.height;
        }
        auto* hit=ui::PickSceneControl(display.scenes,int(event.x),int(event.y),false);
        std::printf("click %s hit %s\n",name,hit?hit->name.c_str():"none");
        auto* target=hit;
        while (target && target!=e) target=static_cast<ui::Element*>(target->parent);
        Check(target==e,"button not reachable");
        for (auto type:{MET_ButtonPress,MET_ButtonRelease}) {
            event.type=type;
            if (launched) ui.ticks.Dispatch(*hit,event);
            else frontend.Dispatch(*hit,event);
        }
        if (launched) ui.ticks.Update(1.f/60,&ui.stack);
        else frontend.Update(1.f/60);
        Check(lua_gettop(L)==0,"stack after click");
    }
    std::unique_ptr<SessionLaunch> Launch() {
        Check(frontend.Initialize(),"menu startup");
        Click(*frontend.main.menu,"rb_skirmish");
        Click(*frontend.main.menu,"rb_creategame");
        auto& setup=frontend.setup;
        Check(setup.map && setup.active,"skirmish map");
        map=setup.map->name;
        Click(*setup.menu,"p2_empty_bg");
        Check(setup.playerList.element,"AI list");
        auto key=setup.playerList.element->name;
        Click(*setup.menu,key.c_str(),false,2);
        Click(*setup.menu,"btn_launch");
        frontend.Update(4);
        Check(launches.Pending() && launches.Pending()->mManager,"local match failed to launch");
        auto pending=launches.Take();
        frontend.Shutdown();
        Check(display.scenes.empty() && ui.ticks.focus==nullptr,"main menu still attached");
        return pending;
    }
    void Exercise() {
        auto pending=Launch();
        auto* manager=dynamic_cast<SCGameSessionManager*>(pending->mManager.get());
        Check(manager && manager->PlayerCount()==2,"expected two army slots");
        Match match;
        services->world=match.world.get();
        auto baseline=ui.actions.Size();
        auto events=frontend.services.summary;
        std::string trace;
        services->initializeSummary=[&] { trace+="i"; };
        services->populateSummary=[&] { trace+="p"; };
        services->toggleSummary=[&](bool v) { trace+=v?'y':'n'; };
        auto stale=services->toggleSummary;
        {
            MultiplayerResultsMenu results(ui,L,*manager,*services,events);
            stale=services->toggleSummary;
            Check(!events->gameEnded && !events->pending,"premature game end");
            manager->NotifyGameEnded();
            Check(events->gameEnded && events->pending,"missing game-end listener");
            commands.clear();
            results.Update();
            auto* scene=services->summary;
            Check(scene && scene->visible && scene->active && services->summaryVisible,"results not shown");
            Check(!events->pending && results.menu.players.size()==2 && results.menu.localWon,"missing game data");
            Check(results.menu.winners.size()==1 && results.menu.losers.size()==1,"winner split");
            auto text=[&](const char* name) {
                auto* item=scene->Find(name);
                if (!item) throw std::runtime_error(std::string("Missing ")+name);
                return item->style.text;
            };
            std::printf("overview %zu controls %s [%s] [%s] %s %s\n",scene->Layers().size(),
                        text("label_title").c_str(),text("label_mapname").c_str(),
                        text("label_matchtime").c_str(),text("p1_score_val").c_str(),text("p8_score_val").c_str());
            Check(text("label_title")=="SUMMARY","localized title");
            Check(text("label_mapname")==map && !map.empty(),"scenario label");
            Check(text("label_matchtime").find("01:01:12")!=std::string::npos,"clock");
            Check(text("p1_score_val")=="1000" && text("p8_score_val")=="250","scores");
            Check(!text("p1_name").empty() && !text("p8_name").empty(),"player names");
            Check(scene->Find("p1_score")->style.fill==1.f && scene->Find("p8_score")->style.fill==.25f,"bars");
            manager->ShowSummary();
            Check(services->summary==scene && commands.size()==1,"duplicate initialization");
            for (auto* name:{"units","resources","research","summary"}) {
                Click(*scene,(std::string("rb_")+name).c_str(),true);
                Check(scene->Find((std::string("g_")+name).c_str())->visible,"page inactive");
            }
            for (auto* section:{"_un_","_re_","_ra_"}) {
                auto value=[&](int row) {
                    auto id="p"+std::to_string(row)+section+"1";
                    return text(id.c_str());
                };
                auto a=value(1),b=value(2);
                Check((a=="99" && b=="72") || (a=="72" && b=="99"),"detail values");
            }
            Click(*scene,"btn_quit",true);
            Check(exit.Pending() && !services->summaryVisible && !scene->visible,"result exit");
            Check(commands.size()==2 && commands.front()=="ren_Oblivion true" &&
                  commands.back()=="ren_Oblivion false","render command order");
            manager->ShowSummary();
            Check(services->summary==scene && scene->visible && services->summaryVisible,"results reopen");
        }
        Check(!services->summary && !services->summaryVisible && !ui.stack.Find("mpsummary"),"results retained");
        Check(display.scenes.empty() && ui.actions.Size()==baseline && !ui.ticks.focus,"bindings retained");
        stale(true);
        Check(trace.empty(),"stale callback");
        manager->ShowSummary();
        Check(trace=="ipy","prior hooks not restored");
        services->initializeSummary={};services->populateSummary={};services->toggleSummary={};
        services->world=nullptr;
        Check(!prefs.HasFile() && lua_gettop(L)==0,"user context leaked");
        std::printf("released results and restored callbacks\n");
    }
};
} // namespace

int main() {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Mount files;
        Test test;
        test.Exercise();
        std::puts("stockresults passed");
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"stockresults: %s\n",e.what());
        return 1;
    }
}
