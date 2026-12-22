#include "MainMenu.h"
#include "GameSessionManager.h"
#include "MauiEvent.h"
#include "ScriptState.h"
#include "SkirmishSetup.h"
#include "mainmulti_fixture.h"
#include "skirmishmaps_fixture.h"

namespace mainmulti {
using namespace Moho;
struct Port {
    MainMenuHost host;
    std::unique_ptr<MainMenu> menu;
    SkirmishSetup maps;
    ui::Scene scene;
    ui::Element items[Count];
    GameSessionManager existing,inactive,hosting{GSMGameData{},0};
    GameSessionManager* session=nullptr;
    bool dlc=false,dialog=false,refreshSlots=false,refreshMap=false,captured=false;
    std::function<void()> respond;
    Port() {
        ScriptState vm;
        Check(!vm.Run(skirmishmaps::script,"@maps") && !vm.Run("seed=0","@fixture"));
        maps.Load(vm.Get(),skirmishmaps::Paths(),{});
        for (U i=0;i<Count;++i) {
            auto& item=items[i];
            item.name=names[i];
            if (i!=Group) item.SetParent(items+Group);
            scene.AddLayer(item);
        }
        host.transitions.hide=[](auto&) { std::printf(" hide"); };
        host.dlcEnabled=&dlc;
        host.localize=Lookup;
        host.skirmish=Skirmish;
        host.ranked=[](bool yes) { Service("ranked",yes); };
        host.hostGame=[](bool yes) { Service("host",yes); };
        host.browseGames=Browse;
        host.requestExit=Exit;
        host.setMode=Mode;
        host.overlay=Overlay;
        host.chat=[] { std::printf(" chat"); };
        host.leaderboards=[] { std::printf(" boards"); };
        host.activateMods=[] { std::printf(" mods"); };
        host.closeDialog=[&] { Check(dialog);dialog=false;std::printf(" close"); };
        host.dialogVisible=[&] { return dialog; };
        host.cancelQuickMatch=[] { std::printf(" cancel"); };
        host.dialog=[&](const MainMenuDialog& p) {
            Check(p.cancel.empty());
            Prompt(p.message.c_str(),p.accept.c_str(),bool(p.confirm));
            respond=p.confirm;
            dialog=true;
        };
        host.primaryCaptured=[&] { return !trial.HasController() || captured; };
        host.capturePrimary=[&] { captured=true;std::printf(" capture"); };
        host.displayName=[] { return trial.Name(); };
        host.hasAvatar=[] { return trial.HaveAvatar(); };
        host.applyAvatar=[](ui::Element& e) {
            Check(e.name==names[Avatar] && e.visible);std::printf(" avatar");
        };
        host.loadSetup=[](bool yes,bool dlc) { Check(yes);Service("setup",dlc); };
        host.catalog=&maps;
        host.lastScenario=[] { std::printf(" scenario");return trial.Map(); };
        host.ticks=[] { return trial.Ticks(); };
        host.quickMatch=[](const GSMGameData& g) {
            Check(g.mUnknownD0 && g.mUnknown44==1000 && !g.mUnknownDC && !g.mUnknown40 &&
                  g.mUnknown24==8 && g.mUnknownD1 && g.mUnknownD4==-1 && !g.mUnknownDD &&
                  g.mUnknown1A0==4);
            Game(g.mUnknown48.c_str(),g.mUnknown64.c_str(),g.mUnknown84.c_str(),g.mUnknownBC);
        };
        host.session=&session;
        host.currentSession=[](auto*) { return trial.Valid(); };
        host.skirmishRefreshSlots=&refreshSlots;
        host.skirmishRefreshMap=&refreshMap;
    }
    GameSessionManager* Received() {
        if (trial.Missing()) return nullptr;
        return trial.Hosting()?&hosting:&inactive;
    }
    void Start() {
        dlc=trial.DLC();
        host.controller=trial.Controller();
        host.catalogReady=trial.Ready();
        host.allowMultiplayer=trial.Allow();
        captured=trial.Captured();
        session=trial.Current()?&existing:nullptr;
        dialog=trial.Dialog();
        refreshSlots=refreshMap=false;
        respond={};
        items[Group].name=trial.HasGroup()?names[Group]:"missing";
        items[Group].SetVisible(false);
        items[Label].style.text="old";
        menu=std::make_unique<MainMenu>(host);
        menu->menu=&scene;
        Reopen();
    }
    void Reopen() { menu->active=scene.visible=true; }
    void Refresh() { menu->RefreshUser(); }
    bool Dispatch(U id) {
        MauiEvent event;
        event.button=trial.Select()?EMJB_A:EMJB_B;
        return menu->Dispatch(MainMenuAction(id),event,items+Avatar,trial.Argument());
    }
    void CancelDialog() { if (respond) { respond();respond={}; } }
    void JoinStarted() { menu->JoinStarted(); }
    void JoinResult() { menu->JoinResult(trial.Success(),trial.Error(),Received()); }
    void QuickResult() { Check(menu->QuickMatchResult(Received(),trial.Status())); }
    void Update() { menu->Update(); }
    void State() {
        Dump(menu->active,dialog,refreshMap,refreshSlots,session==&existing?1:session?2:0,
             items[Group].visible,items[Label].style.text.c_str());
    }
    void Stop() { respond={};menu.reset(); }
};
} // namespace mainmulti
int main(int argc,char** argv) { return mainmulti::Run<mainmulti::Port>(argc,argv); }
