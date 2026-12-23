#include "saveloadmenu_fixture.h"
#include "../src/moho/SaveLoadMenu.h"

namespace saveloadmenu {
using namespace Moho;
struct Native {
    SaveLoadMenuHost host;
    SaveLoadMenu menu{host};
    ui::Scene scene;
    ui::Element widgets[Count],*focused=nullptr;
    bool navigation=false,transitioning=false;
    int Id(const ui::Element* p) { return p?int(p-widgets):-1; }
    explicit Native(Trial t) {
        scene.visible=t.Visible();
        scene.active=t.Active();
        for (int j=0;j<Count;++j) {
            widgets[j].name=controls[j];
            widgets[j].visible=bool(t.i&(1u<<(j%10)));
            if (j!=Context || t.Available()) scene.AddLayer(widgets[j]);
        }
        focused=t.i%5?&widgets[Old]:nullptr;
        navigation=t.i&128;
        transitioning=t.i&256;
        host.controller=t.Controller();
        host.navigation=&navigation;
        host.transitioning=&transitioning;
        host.load=[this](const char* alias,const char* file) {
            mainmenu::Load(alias,file);
            return &scene;
        };
        host.remove=mainmenu::Remove;
        host.transitions.show=[](ui::Scene&) { mainmenu::Transition(true); };
        host.transitions.hide=[](ui::Scene&) { mainmenu::Transition(false); };
        host.bind=[](const char* name,SaveLoadAction action) { mainmenu::Add(name,U(action)); };
        host.unbind=mainmenu::Drop;
        host.localize=Local;
        host.setText=[](ui::Element& e,const std::string& value) { Action(e.name.c_str(),value); };
        host.focused=[this] { return focused; };
        host.focus=[this](ui::Element* e) { Focus(Id(e));focused=e; };
        host.raise=[](ui::Scene*) { Raised(); };
        host.editFocus=[](ui::Element&,bool value) { mainmenu::Service("edit",value); };
        host.refreshList=[](SaveLoadMenu&) { Populate(); };
        if (t.i%3==1) host.requestPause=[](bool b) { mainmenu::Service("pause",b); };
    }
    void Initialize() { menu.Initialize(); }
    void SetFirst(int first) { menu.SetFirst(first); }
    void Open(bool load,bool story) { menu.Open(load?1:0,story); }
    void Show(bool show) { menu.Activate(show); }
    void Reset() { menu.ResetSelection(); }
    void ResetList() { menu.ResetList(); }
    void Dump() {
        Check(menu.Current()==&scene && menu.Name().empty() && menu.Pending().empty());
        U flags=0;
        for (int j=0;j<Count;++j) if (widgets[j].visible) flags|=1u<<j;
        State(menu.Initialized(),menu.Active(),scene.visible,navigation,menu.Mode(),menu.Campaign(),
              menu.First(),menu.Total(),Id(menu.Selection()),flags);
    }
    void Shutdown() {
        menu.Shutdown();
        Check(!menu.Initialized() && !menu.First() && !menu.Total() && !menu.Current() && !menu.Selection());
    }
};
} // namespace saveloadmenu
int main(int argc,char** argv) { return saveloadmenu::Run<saveloadmenu::Native>(argc,argv); }
