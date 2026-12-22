#include "mainmenu_fixture.h"
#include "../src/moho/MainMenu.h"

namespace mainmenu {
using namespace Moho;
struct Native {
    MainMenuHost host;
    MainMenu state{host};
    ui::Scene screen;
    ui::Element items[Count],fallback;
    bool navigation=false,enabled=false;
    int wheel=0;
    Native() {
        host.dlcEnabled=&enabled;
        host.navigation=&navigation;
        host.defaultFocus=&fallback;
        host.load=[&](const char* name,const char* file) { Load(name,file);return &screen; };
        host.remove=Remove;
        host.bind=[](const char* name,MainMenuAction action) { Add(name,U(action)); };
        host.unbind=Drop;
        host.localize=Localize;
        host.configureWheel=[&](ui::Element& e,int n) { Check(&e==&items[Wheel]);wheel=n; };
        host.transitions.show=[&](ui::Scene& s) { Check(&s==&screen && s.visible && s.active);Transition(true); };
        host.transitions.hide=[&](ui::Scene& s) { Check(&s==&screen && !s.visible && s.active);Transition(false); };
        host.focus=[&](ui::Element* e) {
            Check(e==&items[Wheel] || e==&fallback);
            Service("focus",e==&items[Wheel]);
        };
        host.closeSession=[] { std::printf(" close"); };
        host.refreshUser=[] { std::printf(" refresh"); };
        host.frameUpdates=[](bool show) { Service("frame",show); };
        host.userUpdates=[](bool show) { Service("user",show); };
        host.joinRequests=[](bool show) { Service("request",show); };
        host.joinResults=[](bool show) { Service("result",show); };
        host.acceptRequests=[](bool show) { Service("accept",show); };
        host.selectUser=[](const std::string& value) { User(value.c_str()); };
    }
    void Start() {
        navigation=true;
        enabled=trial.Enabled();
        host.dlcAvailable=trial.Available();
        host.controller=trial.Controller();
        screen=ui::Scene{};
        screen.visible=trial.Visible();
        screen.active=trial.Active();
        for (int i=0;i<Count;++i) {
            auto& item=items[i];
            item.name=names[i];
            item.visible=trial.Shown(i);
            item.style.text.clear();
            if (trial.Has(i)) screen.AddLayer(item);
        }
        state.active=true;
        wheel=0;
        state.Initialize();
        Check(state.menu==&screen && !state.active);
        U mask=0;
        for (int i=0;i<Count;++i) if (items[i].visible) mask|=1u<<i;
        Controls(items[Version].style.text,wheel,mask);
    }
    void Activate(bool show) {
        state.Activate(show);
        Status(state.active,screen.visible,navigation);
    }
    void Stop() {
        state.Shutdown();
        Check(!state.menu && !state.active);
    }
};
} // namespace mainmenu

int main(int argc,char** argv) { return mainmenu::Run<mainmenu::Native>(argc,argv); }
