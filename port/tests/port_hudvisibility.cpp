#include "../src/moho/HudController.h"
#include "../src/moho/HudTooltip.h"
#include "../src/moho/CustomScene.h"
#include "../src/moho/UISceneConsole.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "uiscene_fixture.h"
#include "hudvisibility_fixture.h"

namespace hudvisibility {
using namespace Moho::ui;
struct Native {
    Trial t;
    uiscene::Memory io;
    SceneDisplay display;
    SceneRuntime ui{io,display};
    Scene panel[LayerCount];
    Element first,second;
    HudTooltipHost tooltipHost;
    HudTooltip tooltip{tooltipHost};
    CustomSceneHost alias{ui.actions};
    CustomScene custom{alias};
    HudControllerHost host{ui};
    HudController hud{host};
    bool world=true;
    HudPanel* layers[LayerCount]{&host.top,&host.idle,&host.selection,&host.hoverInfo,
        &host.strategic,nullptr,&host.reticle,nullptr,&host.transmission,nullptr,&host.replay};
    HudPanel* flags[ActionCount]{&host.construction,&host.research,&host.scoreboard,&host.chat,
        &host.options,&host.saves,&host.objectives,&host.selection,&host.commands,
        &host.menu,&host.hoverInfo,&host.strategic,&host.dialogs,&host.movie,&host.replayMenu};
    explicit Native(Trial trial):t(trial) {
        host.controller=t.Controller();
        host.replayMode=t.ReplayMode();
        host.hidden=tooltipHost.hidden=t.Hidden();
        host.hasSession=true;
        host.menu.available=false;
        host.tooltip=&tooltip;
        host.custom=&custom;
        alias.load=[this](const char*,const char*) { return t.Attached(Custom)?panel+Custom:nullptr; };
        custom.Load("trial");
        host.topLeft=&first;
        host.topRight=&second;
        ui.inputChanged=[](bool state) { Trace(Input,state); };
        host.worldInput=[this](bool state) { world=state; };
        for (U i=0;i<Refresh;++i) flags[i]->activate=[i](bool value) { Trace(i,value); };
        host.selection.refresh=[] { Trace(Refresh,true); };
        host.reticle.activate=[this](bool show) {
            if (t.Controller() && host.reticle.scene) panel[Reticle].visible=show && !t.Hidden();
        };
        host.transmission.activate=[this](bool show) {
            if (host.transmission.scene) panel[Transmission].visible=show;
        };
        Reset();
    }
    void Reset() {
        world=true;
        hud.blocked=ui.disabled=false;
        first.visible=second.visible=true;
        for (U i=0;i<LayerCount;++i) {
            panel[i].visible=t.Visible(i);
            panel[i].active=t.Active(i);
            if (layers[i]) {
                layers[i]->scene=t.Attached(i)?panel+i:nullptr;
                layers[i]->requested=t.Requested(i);
            }
        }
        host.strategicBackground=panel+Background;
        tooltip.scene=t.Attached(Text)?panel+Text:nullptr;
        tooltip.requested=t.Requested(Text);
        for (U i=0;i<Refresh;++i) flags[i]->requested=t.Requested(i+LayerCount);
    }
    void Restore() { hud.RestoreVisibility(); }
    void NIS(bool state) { hud.SetNISActive(state); }
    void Hide() { hud.HideForSummary(); }
    void Inspect() {
        U visible=0,active=U(tooltip.requested)<<Text;
        for (U i=0;i<LayerCount;++i) {
            visible|=U(panel[i].visible)<<i;
            if (layers[i]) active|=U(layers[i]->requested)<<i;
        }
        State(visible,active,hud.blocked,ui.disabled,world,first.visible,second.visible);
    }
};
} // namespace hudvisibility

int main(int argc,char** argv) {
    return hudvisibility::Run<hudvisibility::Native>(argc,argv);
}
