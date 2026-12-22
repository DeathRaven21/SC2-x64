#include "maininput_fixture.h"
#include "FrontendSessionArgs.h"
#include "../src/moho/MainMenu.h"
#include "../src/moho/MauiEvent.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace maininput {
using namespace Moho;
struct Native {
    ScriptState vm;
    MainMenuHost host;
    MainMenu state{host};
    ui::Scene screen;
    ui::Element controls[Count];
    bool enabled=false,blocked=false;
    std::function<void()> finish;
    Native() {
        Check(!vm.Run(setup,"@settings"));
        state.menu=&screen;
        host.lua=vm.Get();
        host.dlcEnabled=&enabled;
        host.localize=Lookup;
        host.transitions.show=[](ui::Scene&) { State(true); };
        host.transitions.hide=[](ui::Scene&) { State(false); };
        host.resume=[] { std::printf(" resume"); };
        host.tutorial=[] { std::printf(" tutorial"); };
        host.exit=[] { std::printf(" exit"); };
        host.campaign=[](bool show) { mainmenu::Service("campaign",show); };
        host.options=[](bool show) { mainmenu::Service("options",show); };
        host.savedGames=Saved;
        host.replays=[](int mode,bool show) { Choice("replay",mode,show); };
        host.pauseBlocked=&blocked;
        host.skirmish=[](int mode,bool value) { Choice("skirmish",mode,value); };
        host.setDLC=[&](bool value) {
            mainmenu::Service("dlc",value);
            if (trial.Accept()) enabled=value;
        };
        host.dialog=[](const MainMenuDialog& d) {
            Prompt(d.message.c_str(),d.accept.c_str(),d.cancel.c_str(),bool(d.confirm));
            if (d.confirm && trial.Accept()) d.confirm();
        };
        host.activateMods=[] { std::printf(" mods"); };
        host.loadSetup=[](bool a,bool b) { Choice("load",a,b); };
        host.openSession=[](const FrontendSessionArgs& args,int mode) {
            Check(args.mUnknown00.empty() && args.mUnknown1C.empty() && args.mUnknown38.empty());
            Check(!args.mUnknown54 && !args.mUnknown55 && !args.mUnknown56 && !args.mUnknown57);
            Check(!args.mUnknown58);
            return Open(mode);
        };
        host.pauseBackdrop=[](bool pause) { if (trial.Backdrop()) mainmenu::Service("backdrop",pause); };
        host.creditsMovie=Movie;
        host.showCredits=[](bool state) { mainmenu::Service("credits",state); };
        host.creditsFinished=[&](std::function<void()> callback) { finish=std::move(callback); };
    }
    void Start() {
        host.controller=trial.Controller();
        blocked=!trial.Pause();
        host.requestPause={};
        if (trial.i%3) host.requestPause=[] { std::printf(" pause"); };
        enabled=trial.Enabled();
        host.allowMultiplayer=trial.Allow();
        host.catalogReady=trial.Ready();
        screen=ui::Scene{};
        for (int i=0;i<Count;++i) {
            auto& e=controls[i];
            e.name=i==Source?trial.SourceName():names[i];
            e.visible=true;
            e.style.text.clear();
            if (trial.Has(Item(i))) screen.AddLayer(e);
        }
        Check(!vm.Run("i="+std::to_string(trial.i),"@case"));
    }
    bool Dispatch(U id) {
        state.active=screen.visible=true;
        MauiEvent event;
        event.type=EMauiEventType(trial.Type());
        event.button=EMauiJoystickButton(trial.Button());
        event.keyCode=int(trial.i%3);
        bool result=state.Dispatch(MainMenuAction(id),event,&controls[Source],trial.Arg());
        if (finish) {
            Check(id==18);
            auto done=finish;
            done();
            Check(!finish);
        }
        Check(!lua_gettop(vm.Get()));
        return result;
    }
    U Mask() const {
        U mask=enabled?0x80:0;
        for (int i=0;i<Count;++i) if (controls[i].visible) mask|=1u<<i;
        return mask;
    }
    const char* Label() const { return controls[Tooltip].style.text.c_str(); }
};
} // namespace maininput
int main(int argc,char** argv) { return maininput::Run<maininput::Native>(argc,argv); }
