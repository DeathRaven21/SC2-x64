#include "optionsmenu_fixture.h"
#include "../src/moho/OptionsMenu.h"
#include "../src/moho/MauiEvent.h"

namespace optionsmenu {
using namespace Moho;
struct Native {
    OptionsMenuHost host;
    std::unique_ptr<OptionsMenu> state;
    ui::Scene scenes[SceneCount];
    ui::Element controls[Count];
    bool nav=false,changed=false,pointer=false;
    int wheel=0;
    int Id(ui::Element* e) { return e?int(e-controls):-1; }
    Native() {
        host.navigation=&nav;
        host.navigationChanged=&changed;
        host.load=[&](const char* alias,const char* name) { return scenes+SceneId(alias,name); };
        host.remove=mainmenu::Remove;
        host.bind=[](const char* name,OptionsAction id) { mainmenu::Add(name,U(id)); };
        host.unbind=mainmenu::Drop;
        host.transitions.hide=[&](ui::Scene& s) { Transition(int(&s-scenes),false); };
        host.transitions.show=[&](ui::Scene& s) { Transition(int(&s-scenes),true); };
        host.focus=[&](ui::Element* e) { Focus(Id(e)); };
        host.toggle=[&](ui::Element& e,bool notify) { Check(e.checked);Toggle(Id(&e),notify); };
        host.radio=[&](ui::Element& e,ui::Element& btn) { Check(Id(&e)==Radio);RadioTab(Id(&btn)); };
        host.wheel=[&](ui::Element& e,int id) { Check(Id(&e)==Wheel);wheel=id; };
        host.configureScrollbar=[&](ui::Element& e) { Check(Id(&e)==Scrollbar); };
        host.localize=Lookup;
        host.backSound=Back;
        host.gameMenu=[](bool b) { mainmenu::Service("game",b); };
        host.mainMenu=[](bool b) { mainmenu::Service("main",b); };
        host.pause=Pause;
        host.blocksCancel=Blocked;
        host.hideGestures=HideGestures;
        host.clearPointer=[&] { pointer=false; };
        host.loadValues=LoadValues;
        host.displayValues=Display;
        host.displayBindings=Bindings;
        host.saveValues=Save;
    }
    void Start() {
        host.inGame=trial.InGame();
        host.controller=trial.Controller();
        host.pauseBlocked=trial.PauseBlocked();
        host.gesturesHidden=trial.GesturesHidden();
        host.bindingsBlocked=trial.BindingsBlocked();
        host.frontendActive=trial.FrontendActive();
        host.mainActive=trial.MainActive();
        nav=changed=false;pointer=true;wheel=0;
        for (int j=0;j<SceneCount;++j) {
            auto& scene=scenes[j];
            scene=ui::Scene{};
            scene.visible=trial.Visible(j);
            scene.active=trial.Active(j);
        }
        for (int j=0;j<Count;++j) {
            auto& e=controls[j];
            e.name=Name(j);
            e.visible=trial.Visible(j);
            e.checked=false;
            e.selectionIndex=trial.TabIndex();
            e.style.text="initial";
            if (trial.Has(j)) scenes[Parent(j)].AddLayer(e);
        }
        state=std::make_unique<OptionsMenu>(host);
        state->layoutIndex=trial.LayoutIndex();
    }
    void Initialize() {
        state->Initialize();
        Check(state->keys.size()==(trial.Controller()?0:12));
        for (U i=0;i<state->keys.size();++i) {
            auto key=state->keys[i];
            auto expected=[&](int k) {
                int n=FirstKey+int(i)*3+k;
                return trial.Has(n)?controls+n:nullptr;
            };
            Check(key.group==expected(0) && key.binding==expected(1) && key.action==expected(2));
        }
    }
    void Activate(bool b) { state->Activate(b); }
    void ScrollListOpen() { state->list=&controls[ScrollList]; }
    bool Dispatch(int id,Input e) {
        MauiEvent event;
        event.type=EMauiEventType(e.type);
        event.keyCode=e.key;
        event.axis=EMauiJoystickAxis(e.axis);
        event.button=EMauiJoystickButton(e.button);
        event.joystickX=e.x;
        event.sampleX=e.sampleX;
        return state->Dispatch(OptionsAction(id),event,&controls[Tab],trial.TooltipKey());
    }
    void Flags() {
        optionsmenu::Flags(state->active,state->initialized,nav,changed,state->layoutIndex,
            state->page?int(state->page-scenes):-1,Id(state->selected),Id(state->list),
            Id(state->dropdown),wheel,pointer,controls[Tooltip].style.text.c_str());
    }
    bool Visible(int j) { return scenes[j].visible; }
    int Flags(int j) { return controls[j].visible+2*controls[j].checked; }
    void Stop() {
        state->Shutdown();
        Check(!state->active && !state->initialized && !state->menu && !state->layout && state->keys.empty());
        state.reset();
    }
};
} // namespace optionsmenu
int main(int argc,char** argv) { return optionsmenu::Run<optionsmenu::Native>(argc,argv); }
