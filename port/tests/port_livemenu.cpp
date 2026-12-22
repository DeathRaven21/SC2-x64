#include "livemenu_fixture.h"
#include "../src/moho/LiveMenu.h"
#include "../src/moho/MauiEvent.h"

namespace livemenu {
using namespace Moho;
struct Native {
    LiveMenuHost host;
    LiveMenu state{host};
    ui::Scene scene;
    ui::Element controls[Count],fallback;
    bool nav=false,wheel=true;
    Native() {
        host.navigation=&nav;
        host.defaultFocus=&fallback;
        host.load=[&](const char* alias,const char* name) { mainmenu::Load(alias,name);return &scene; };
        host.remove=mainmenu::Remove;
        host.bind=[](const char* name,LiveMenuAction id) { mainmenu::Add(name,U(id)); };
        host.unbind=mainmenu::Drop;
        host.transitions.hide=[](ui::Scene&) { mainmenu::Transition(false); };
        host.transitions.show=[](ui::Scene&) { mainmenu::Transition(true); };
        host.refresh=[&](ui::Element& e) { Check(!e.enabled);Refresh(U(&e-controls)); };
        host.configureWheel=[&](ui::Element& e,bool value) { Check(&e==&controls[Wheel]);wheel=value; };
        host.focus=[&](ui::Element* e) {
            Check(e==&controls[Wheel] || e==&fallback);
            mainmenu::Service("focus",e==&controls[Wheel]);
        };
        host.frameUpdates=[](bool show) { mainmenu::Service("frame",show); };
        host.localize=Lookup;
        host.mainMenu=[](bool show) { mainmenu::Service("main",show); };
        host.backSound=Back;
    }
    void Start() {
        host.controller=trial.Controller();
        nav=wheel=true;
        scene=ui::Scene{};
        scene.visible=trial.Visible();
        scene.active=trial.Active();
        for (int j=0;j<Count;++j) {
            controls[j].name=names[j];
            controls[j].enabled=true;
            controls[j].style.text.clear();
            if (trial.Has(j)) scene.AddLayer(controls[j]);
        }
        state.active=true;
        state.Initialize();
    }
    void Activate(bool show) { state.Activate(show); }
    bool Dispatch(U id) {
        MauiEvent event;
        event.type=EMauiEventType(trial.Type());
        event.button=EMauiJoystickButton(trial.Button());
        return state.Dispatch(LiveMenuAction(id),event,&controls[Source]);
    }
    void Status() {
        U mask=!controls[Rankings].enabled | (U(!controls[Market].enabled)<<1) | (U(!wheel)<<2);
        livemenu::Status(state.active,scene.visible,nav,mask,controls[Label].style.text);
    }
    void Stop() {
        state.pending=trial.i%3==0;
        state.Update();
        Check(!state.pending);
        state.Shutdown();
        Check(!state.menu);
    }
};
} // namespace livemenu
int main(int argc,char** argv) { return livemenu::Run<livemenu::Native>(argc,argv); }
