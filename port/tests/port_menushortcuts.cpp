#include "menushortcuts_fixture.h"
#include "../src/moho/MainMenu.h"
#include "../src/moho/LiveMenu.h"
#include "../src/moho/HostGameMenu.h"
#include "../src/moho/RankedMenu.h"

namespace menushortcuts {
using namespace Moho;
struct Native {
    ui::Element items[Count];
    ui::Scene home,scene,hostScene;
    MainMenuHost host;
    MainMenu main{host};
    LiveMenuHost liveHost;
    LiveMenu live{liveHost};
    HostGameMenuHost gameHost;
    HostGameMenu game{gameHost};
    RankedMenuHost rankedHost;
    RankedMenu ranked{rankedHost};
    bool navigation=false;
    std::function<void()> credit;

    void Start() {
        for (int j=0;j<Count;++j) {
            items[j].name=names[j];
            if (j<Wheel) hostScene.AddLayer(items[j]);
        }
        gameHost.load=[this](const char*,const char*) { return &hostScene; };
        game.Initialize();
        gameHost.controlEvent=[this](ui::Element& source,const MauiEvent& e) {
            Toggle(&source==items+Private,source.checked,U(e.type));
            return false;
        };
        gameHost.refreshToggle=[](auto&) { std::printf(" refresh"); };
        game.active=trial.Flag(4);
        items[Lock].checked=trial.Flag(5);
        items[LockMark].visible=trial.Flag(6);
        items[Private].checked=trial.Flag(7);
        items[PrivateMark].visible=trial.Flag(8);
        items[Private].enabled=trial.Flag(9);
        ranked.mode=trial.Mode();
        ranked.faction=trial.Faction();
        main.menu=&home;
        host.controller=liveHost.controller=trial.Controller();
        host.campaign=[](bool show) { Service("campaign",show); };
        host.acceptRequests=[](bool show) { Service("main",show); };
        host.exit=Exit;
        host.creditsFinished=[this](std::function<void()> cb) { credit=std::move(cb); };
        if (trial.Flag(0)) scene.AddLayer(items[Wheel]);
        scene.visible=trial.Flag(1);
        scene.active=trial.Flag(2);
        live.menu=&scene;
        live.active=trial.Flag(3);
        navigation=trial.Flag(10);
        liveHost.navigation=&navigation;
        liveHost.transitions.show=[](auto&) { mainmenu::Transition(true); };
        liveHost.focus=[this](auto* target) { Check(target==items+Wheel);Service("focus",true); };
        liveHost.frameUpdates=[](bool show) { Service("frame",show); };
    }
    void Transition() {
        live.pending=true;
        host.creditsFinished(Credits);
        MainState(main.menu,live.active,scene.visible,navigation,live.pending,bool(credit));
        credit();
        host.creditsFinished({});
        live.Update();
        main.active=true;
        main.RequestCampaign();
        main.active=true;
        main.RequestLive(live);
        MainState(main.menu,live.active,scene.visible,navigation,live.pending,bool(credit));
        Check(main.ForceExitToWindows());
        items[Private].enabled=true;
        Service("enabled",items[Private].enabled);
        Service("ranked",ranked.HasSelection());
    }
    void Key() { game.RequireKey(); }
    void Privacy() { game.TogglePrivate(); }
    void Dump() const {
        Hosting(game.menu,game.active,items[Lock].checked,items[LockMark].visible,
                items[Private].checked,items[PrivateMark].visible);
    }
};
} // namespace menushortcuts
int main(int argc,char** argv) {
    return menushortcuts::Run<menushortcuts::Native>(argc,argv);
}
