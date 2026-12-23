#include "../src/moho/HudController.h"
#include "../src/moho/HudTooltip.h"
#include "../src/moho/HudTooltipSettings.h"
#include "../src/moho/UISceneConsole.h"
#include "../src/moho/SessionLaunch.h"
#include "../src/moho/WldSessionLua.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "uiscene_fixture.h"
#include "hudtick_fixture.h"

namespace hudtick {
using namespace Moho;
using namespace Moho::ui;
static void VerifyRebinding() {
    uiscene::Memory io;
    SceneDisplay display;
    SceneRuntime ui{io,display};
    SessionPhase phase;
    SessionLaunchQueue queue(phase);
    WldSessionLua session(phase,queue);
    int prior=0,active=0;
    session.clearMenus=[&] { ++prior; };
    session.blockPause=[] { return true; };
    HudControllerHost host(ui);
    host.saves.activate=[&](bool) { ++active; };
    {
        HudController first(host),second(host);
        first.BindMenus(session);
        Check(!session.PauseBlocked());
        session.ClearMenus();
        Check(!prior && active==1);
        auto stale=session.clearMenus;
        second.BindMenus(session);
        first.UnbindMenus();
        stale();
        session.ClearMenus();
        Check(prior==1 && active==2);
        {
            WldSessionLua next(phase,queue);
            second.BindMenus(next);
            session.ClearMenus();
            Check(session.PauseBlocked() && !next.PauseBlocked());
            next.ClearMenus();
            Check(prior==2 && active==3);
        }
        for (int n=0;n<128;++n) second.BindMenus(session);
        second.Shutdown();
        Check(session.PauseBlocked());
        session.ClearMenus();
        Check(prior==3 && active==3);
        second.InitializeResearch();
        second.BindMenus(session);
        Check(!session.PauseBlocked());
        second.ShutdownResearch();
        Check(session.PauseBlocked());
        first.BindMenus(session);
        session.blockPause=[] { return false; };
    }
    session.ClearMenus();
    Check(prior==4 && active==3 && !session.PauseBlocked());
}
struct Native {
    Trial t;
    uiscene::Memory io;
    SceneDisplay display;
    SceneRuntime ui{io,display};
    Scene panel,menu,options;
    HudTooltipHost tooltipHost;
    HudTooltip tip{tooltipHost};
    HudControllerHost host{ui};
    HudController hud{host};
    SessionPhase phase;
    SessionLaunchQueue queue{phase};
    WldSessionLua session{phase,queue};
    bool enabled=false;
    explicit Native(Trial trial):t(trial) {
        host.hasSession=t.Session();
        host.replayMode=t.IsReplay();
        host.replayFinished=t.Ended();
        host.research.requested=t.ResearchOpen();
        host.hoverInfo.available=t.HasHover();
        host.movie.available=t.HasMovie();
        host.commands.available=t.HasCommands();
        U code=0;
        for (auto* part:{&host.research,&host.top,&host.objectives,&host.transmission,&host.reticle,
                         &host.hoverInfo,&host.strategic,&host.movie,&host.commands,&host.scoreboard,
                         &host.multiplayerSummary,&host.dialogs,&host.chat,&host.replay}) {
            part->update=[code](float value) {
                if (code==Goals || code==Transmission || code==Reticle ||
                    code==Scoreboard || code==Dialog || code==Chat) Time(code,value);
                else Note(code);
            };
            ++code;
        }
        panel.visible=t.Visible();
        host.tooltip=&tip;
        tip.scene=&panel;
        tip.fade=t.Fade();
        tip.opacity=.25f;
        hud.hover=t.Pending()?&hud.layer:nullptr;
        hud.elapsed=t.Wait();
        HudTooltipSettings::hoverTime=t.Duration();
        host.controller=t.Controller();
        host.dialogs.requested=t.DialogUp();
        host.menu.requested=t.MenuUp();
        host.saves.requested=t.SavesUp();
        host.options.requested=t.OptionsUp();
        host.options.available=t.OptionsReady();
        host.menu.available=t.CanDismiss();
        options.visible=t.OptionsVisible();
        host.menu.scene=&menu;
        host.options.scene=&options;
        host.pauseBlocked=t.Blocked();
        host.toggleReplayPause=[] { Note(Toggle); };
        host.dialogs.activate=[](bool state) { Check(!state);Note(CloseDialog); };
        host.resume=[] { Note(Resume); };
        host.showGestures=[] { Note(Gestures); };
        host.worldInput=[this](bool state) { enabled=state; };
        host.saves.activate=[](bool state) { Check(!state);Note(CloseSave); };
        host.options.initialize=[] { Note(InitOptions); };
        host.options.activate=[](bool state) { Check(!state);Note(CloseOptions); };
        hud.BindMenus(session);
    }
    void Update() {
        hud.Update(t.Delta());
        Timers(hud.hover!=nullptr,Bits(hud.elapsed),Bits(tip.fade),Bits(tip.opacity));
    }
    bool Blocked() { return session.PauseBlocked(); }
    void Clear() {
        session.ClearMenus();
        State(ui.ticks.focus==&hud.layer,enabled,menu.visible,host.menu.requested,!host.options.requested);
    }
};
} // namespace hudtick

int main(int argc,char** argv) {
    hudtick::VerifyRebinding();
    return hudtick::Cases<hudtick::Native>(argc,argv);
}
