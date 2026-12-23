#include "../src/moho/HudController.h"
#include "../src/moho/CustomScene.h"
#include "../src/moho/GameLightFx.h"
#include "../src/moho/SessionExit.h"
#include "../src/moho/UISceneConsole.h"
#include "../src/moho/UserResearch.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "uiscene_fixture.h"
#include "hudlifecycle_fixture.h"

namespace hudlifecycle {
using namespace Moho;
using namespace Moho::ui;
struct Native {
    Trial t;
    uiscene::Memory io;
    SceneDisplay display;
    SceneRuntime ui{io,display};
    SessionPhase phase;
    SessionExit exiting{phase};
    GameLightFx lights;
    UserArmy army;
    CustomSceneHost alias{ui.actions};
    CustomScene custom{alias};
    HudControllerHost host{ui};
    HudController hud{host};
    explicit Native(Trial trial):t(trial) {
        hud.loadingSave=t.Loaded();
        ui.inputChanged=Input;
        host.phase=&phase;
        host.exiting=&exiting;
        host.lights=&lights;
        host.custom=&custom;
        alias.remove=[](const char* name) { Check(!*name);Notify('-',Custom); };
        army.mVariable.mPlayerColor=t.Color();
        host.focusArmy=[this] { return t.Session() && t.Focus()>=0 && t.HasArmy()?&army:nullptr; };
        host.saveOptions=[](bool all,bool apply) { Check(all && apply);Notify('s',Options); };
        U id=0;
        for (auto* panel:{&host.strategic,&host.construction,&host.selection,&host.top,
             &host.research,&host.hoverInfo,&host.commands,&host.groups,&host.tooltipPanel,
             &host.transmission,&host.objectives,&host.reticle,&host.scoreboard,&host.idle,
             &host.menu,&host.movie,&host.campaignSummary,&host.chat,&host.options,&host.saves,
             &host.challenge,&host.replayMenu,&host.replay,&host.dialogs,&host.multiplayerSummary}) {
            panel->initialize=[id] { Notify('+',id); };
            panel->refresh=[id] { Notify('r',id); };
            panel->shutdown=[id] { Notify('-',id); };
            ++id;
        }
        Check(id==Custom);
    }
    void Initialize() { hud.Initialize();Check(ui.actions.Size()==2 && exiting.GameCallback()); }
    void Research() { hud.InitializeResearch(); }
    void Activate() { hud.Activate(); }
    void Refresh() { display.NotifyUpdate(); }
    void Inspect() {
        Check(lights.CurrentColor()==lights.DefaultColor());
        State(ui.ticks.focus==&hud.layer,exiting.GameCallback()!=nullptr,host.defaultLayer==&hud.layer,
              ui.textures.collecting,hud.loadingSave,ui.actions.Size()!=0,lights.CurrentColor());
    }
    void Shutdown() {
        if (t.ResearchOnly()) hud.ShutdownResearch();
        else {
            hud.blocked=ui.disabled=true;
            hud.Shutdown();
            Check(!hud.blocked && !ui.disabled);
        }
        Check(!exiting.GameCallback() && !ui.actions.Size());
    }
};
} // namespace hudlifecycle

int main(int argc,char** argv) {
    return hudlifecycle::Run<hudlifecycle::Native>(argc,argv);
}
